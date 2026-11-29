#include "repository/StudentRepository.hpp"

#include <string>
#include <utility>

namespace sis {
namespace {

constexpr const char* kColumns =
    "id, name, surname, department, email, "
    "created_at::text AS created_at, updated_at::text AS updated_at";

Student studentFromRow(const pqxx::row& row) {
    Student student;
    student.id = row["id"].as<long long>();
    student.name = row["name"].as<std::string>();
    student.surname = row["surname"].as<std::string>();
    student.department = row["department"].as<std::string>();
    student.email = row["email"].as<std::string>();
    student.createdAt = row["created_at"].as<std::string>();
    student.updatedAt = row["updated_at"].as<std::string>();
    return student;
}

bool isUniqueViolation(const pqxx::sql_error& error) {
    return std::string(error.sqlstate()) == "23505";
}

}  // namespace

bool StudentPatch::empty() const {
    return !name.has_value() && !surname.has_value() &&
           !department.has_value() && !email.has_value();
}

StudentRepository::StudentRepository(Database& database) : database_(database) {}

Student StudentRepository::create(const Student& student) {
    const std::string sql =
        "INSERT INTO students (id, name, surname, department, email) "
        "VALUES ($1, $2, $3, $4, $5) RETURNING " +
        std::string(kColumns);

    try {
        return database_.withTransaction([&](pqxx::work& txn) {
            const pqxx::result result = txn.exec_params(
                sql, student.id, student.name, student.surname,
                student.department, student.email);
            return studentFromRow(result[0]);
        });
    } catch (const pqxx::sql_error& error) {
        if (isUniqueViolation(error)) {
            throw DuplicateEmailError("A student with email '" + student.email +
                                      "' already exists.");
        }
        throw RepositoryError(std::string("Could not create student: ") +
                              error.what());
    } catch (const DatabaseError&) {
        throw;
    } catch (const std::exception& error) {
        throw RepositoryError(std::string("Could not create student: ") +
                              error.what());
    }
}

std::optional<Student> StudentRepository::findById(long long id) {
    const std::string sql =
        std::string("SELECT ") + kColumns + " FROM students WHERE id = $1";

    try {
        const pqxx::result result =
            database_.withTransaction([&](pqxx::work& txn) {
                return txn.exec_params(sql, id);
            });
        if (result.empty()) {
            return std::nullopt;
        }
        return studentFromRow(result[0]);
    } catch (const DatabaseError&) {
        throw;
    } catch (const std::exception& error) {
        throw RepositoryError(std::string("Could not read student: ") +
                              error.what());
    }
}

std::vector<Student> StudentRepository::list(const ListOptions& options) {
    const std::string sql =
        std::string("SELECT ") + kColumns +
        " FROM students "
        "WHERE ($1 = '' OR department = $1) "
        "AND ($2 = '' OR name ILIKE '%' || $2 || '%' "
        "     OR surname ILIKE '%' || $2 || '%' "
        "     OR email ILIKE '%' || $2 || '%') "
        "ORDER BY id LIMIT $3";

    try {
        const pqxx::result result =
            database_.withTransaction([&](pqxx::work& txn) {
                return txn.exec_params(sql, options.department, options.search,
                                       options.limit);
            });

        std::vector<Student> students;
        students.reserve(result.size());
        for (const auto& row : result) {
            students.push_back(studentFromRow(row));
        }
        return students;
    } catch (const DatabaseError&) {
        throw;
    } catch (const std::exception& error) {
        throw RepositoryError(std::string("Could not list students: ") +
                              error.what());
    }
}

std::optional<Student> StudentRepository::update(long long id,
                                                 const StudentPatch& patch) {
    const std::string sql =
        std::string("UPDATE students SET ") +
        "name = COALESCE(NULLIF($2, ''), name), "
        "surname = COALESCE(NULLIF($3, ''), surname), "
        "department = COALESCE(NULLIF($4, ''), department), "
        "email = COALESCE(NULLIF($5, ''), email), "
        "updated_at = NOW() "
        "WHERE id = $1 RETURNING " +
        std::string(kColumns);

    try {
        const pqxx::result result =
            database_.withTransaction([&](pqxx::work& txn) {
                return txn.exec_params(sql, id, patch.name.value_or(""),
                                       patch.surname.value_or(""),
                                       patch.department.value_or(""),
                                       patch.email.value_or(""));
            });
        if (result.empty()) {
            return std::nullopt;
        }
        return studentFromRow(result[0]);
    } catch (const pqxx::sql_error& error) {
        if (isUniqueViolation(error)) {
            throw DuplicateEmailError("A student with email '" +
                                      patch.email.value_or("<unchanged>") +
                                      "' already exists.");
        }
        throw RepositoryError(std::string("Could not update student: ") +
                              error.what());
    } catch (const DatabaseError&) {
        throw;
    } catch (const std::exception& error) {
        throw RepositoryError(std::string("Could not update student: ") +
                              error.what());
    }
}

bool StudentRepository::remove(long long id) {
    const std::string sql =
        "DELETE FROM students WHERE id = $1 RETURNING id";

    try {
        return database_.withTransaction([&](pqxx::work& txn) {
            const pqxx::result result = txn.exec_params(sql, id);
            return !result.empty();
        });
    } catch (const DatabaseError&) {
        throw;
    } catch (const std::exception& error) {
        throw RepositoryError(std::string("Could not delete student: ") +
                              error.what());
    }
}

long long StudentRepository::count() {
    try {
        return database_.withTransaction([](pqxx::work& txn) {
            const pqxx::result result =
                txn.exec("SELECT COUNT(*)::bigint AS count FROM students");
            return result[0]["count"].as<long long>();
        });
    } catch (const DatabaseError&) {
        throw;
    } catch (const std::exception& error) {
        throw RepositoryError(std::string("Could not count students: ") +
                              error.what());
    }
}

}  // namespace sis
