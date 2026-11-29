#include "../test_framework.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

#include "db/Database.hpp"
#include "repository/StudentRepository.hpp"

using namespace sis;

namespace {

std::string testDatabaseUrl() {
    const char* value = std::getenv("SIS_TEST_DATABASE_URL");
    return (value == nullptr) ? "" : value;
}

DbConfig testConfig() {
    DbConfig config;
    config.connectionString = testDatabaseUrl();
    config.connectAttempts = 3;
    config.connectDelayMs = 500;
    return config;
}

void resetTable(Database& database) {
    database.withTransaction([](pqxx::work& txn) {
        txn.exec("TRUNCATE TABLE students RESTART IDENTITY");
        return 0;
    });
}

Student makeStudent(long long id,
                    const std::string& name = "Ali",
                    const std::string& email = "ali@school.edu",
                    const std::string& department = "CSE") {
    Student student;
    student.id = id;
    student.name = name;
    student.surname = "Yilmaz";
    student.department = department;
    student.email = email;
    return student;
}

}  // namespace

SIS_TEST(repository_creates_and_finds_a_student) {
    Database database(testConfig());
    StudentRepository repository(database);
    resetTable(database);

    const Student created = repository.create(makeStudent(1001));
    SIS_CHECK_EQ(created.id, 1001LL);
    SIS_CHECK_EQ(created.name, "Ali");
    SIS_CHECK_EQ(created.email, "ali@school.edu");
    SIS_CHECK(!created.createdAt.empty());

    const auto found = repository.findById(1001);
    SIS_CHECK(found.has_value());
    SIS_CHECK_EQ(found->department, "CSE");
}

SIS_TEST(repository_rejects_duplicate_email) {
    Database database(testConfig());
    StudentRepository repository(database);
    resetTable(database);

    repository.create(makeStudent(1001));
    SIS_CHECK_THROWS(
        repository.create(makeStudent(1002, "Veli", "ali@school.edu")),
        DuplicateEmailError);
    SIS_CHECK_EQ(repository.count(), 1LL);
}

SIS_TEST(repository_updates_only_given_fields) {
    Database database(testConfig());
    StudentRepository repository(database);
    resetTable(database);

    repository.create(makeStudent(1001));

    StudentPatch patch;
    patch.email = "ali.yilmaz@school.edu";
    const auto updated = repository.update(1001, patch);

    SIS_CHECK(updated.has_value());
    SIS_CHECK_EQ(updated->email, "ali.yilmaz@school.edu");
    SIS_CHECK_EQ(updated->name, "Ali");
    SIS_CHECK_EQ(updated->surname, "Yilmaz");
}

SIS_TEST(repository_update_returns_nullopt_for_missing_student) {
    Database database(testConfig());
    StudentRepository repository(database);
    resetTable(database);

    StudentPatch patch;
    patch.name = "Nobody";
    SIS_CHECK(!repository.update(9999, patch).has_value());
}

SIS_TEST(repository_deletes_a_student) {
    Database database(testConfig());
    StudentRepository repository(database);
    resetTable(database);

    repository.create(makeStudent(1001));
    SIS_CHECK(repository.remove(1001));
    SIS_CHECK(!repository.findById(1001).has_value());
    SIS_CHECK(!repository.remove(1001));
}

SIS_TEST(repository_lists_with_department_search_and_limit) {
    Database database(testConfig());
    StudentRepository repository(database);
    resetTable(database);

    repository.create(makeStudent(1001, "Ali", "ali@school.edu", "CSE"));
    repository.create(makeStudent(1002, "Veli", "veli@school.edu", "EE"));
    repository.create(makeStudent(1003, "Ayse", "ayse@school.edu", "CSE"));

    ListOptions byDepartment;
    byDepartment.department = "CSE";
    SIS_CHECK_EQ(repository.list(byDepartment).size(), 2U);

    ListOptions bySearch;
    bySearch.search = "veli";
    SIS_CHECK_EQ(repository.list(bySearch).size(), 1U);

    ListOptions limited;
    limited.limit = 2;
    SIS_CHECK_EQ(repository.list(limited).size(), 2U);
}

SIS_TEST(repository_transaction_rolls_back_on_error) {
    Database database(testConfig());
    StudentRepository repository(database);
    resetTable(database);

    repository.create(makeStudent(1001));

    bool threw = false;
    try {
        database.withTransaction([&](pqxx::work& txn) {
            txn.exec_params(
                "INSERT INTO students (id, name, surname, department, email) "
                "VALUES ($1, $2, $3, $4, $5)",
                1002LL, "Veli", "Kaya", "CSE", "ali@school.edu");
            return 0;
        });
    } catch (const pqxx::sql_error&) {
        threw = true;
    }

    SIS_CHECK(threw);
    SIS_CHECK_EQ(repository.count(), 1LL);
    SIS_CHECK(!repository.findById(1002).has_value());
}

int main() {
    if (testDatabaseUrl().empty()) {
        std::cout << "[SKIP] SIS_TEST_DATABASE_URL is not set; "
                     "integration tests were not run.\n";
        return 0;
    }
    return sistest::runAll();
}
