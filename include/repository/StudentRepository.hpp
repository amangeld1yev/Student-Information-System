#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "db/Database.hpp"
#include "model/Student.hpp"

namespace sis {

class RepositoryError : public std::runtime_error {
public:
    explicit RepositoryError(const std::string& message)
        : std::runtime_error(message) {}
};

/// Raised when the UNIQUE constraint on `students.email` is violated.
class DuplicateEmailError : public RepositoryError {
public:
    explicit DuplicateEmailError(const std::string& message)
        : RepositoryError(message) {}
};

/// Fields to change in an update. Empty optionals mean "keep current value".
struct StudentPatch {
    std::optional<std::string> name;
    std::optional<std::string> surname;
    std::optional<std::string> department;
    std::optional<std::string> email;

    bool empty() const;
};

struct ListOptions {
    std::string department;
    std::string search;
    int limit{100};
};

class StudentRepository {
public:
    explicit StudentRepository(Database& database);

    Student create(const Student& student);
    std::optional<Student> findById(long long id);
    std::vector<Student> list(const ListOptions& options = {});
    std::optional<Student> update(long long id, const StudentPatch& patch);
    bool remove(long long id);
    long long count();

private:
    Database& database_;
};

}  // namespace sis
