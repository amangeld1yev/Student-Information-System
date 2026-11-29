#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>

#include "model/Student.hpp"

namespace sis {

/// Thrown when user-supplied input does not satisfy the validation rules.
class ValidationError : public std::runtime_error {
public:
    explicit ValidationError(const std::string& message)
        : std::runtime_error(message) {}
};

namespace validation {

constexpr std::size_t kMaxNameLength = 50;
constexpr std::size_t kMaxDepartmentLength = 10;
constexpr std::size_t kMaxEmailLength = 254;
constexpr long long kMaxStudentId = 999999999999LL;

/// Removes leading and trailing whitespace.
std::string trim(const std::string& value);
std::string toUpperAscii(const std::string& value);
std::string toLowerAscii(const std::string& value);

/// Parses a student id from a CLI string. Throws ValidationError.
long long parseId(const std::string& value);

void validateId(long long id);
void validateName(const std::string& value, const std::string& field);
void validateDepartment(const std::string& value);
void validateEmail(const std::string& value);

/// Trims text fields, upper-cases the department and lower-cases the email.
Student normalizeStudent(Student student);

/// Runs every field validator on an already normalised student.
void validateStudent(const Student& student);

}  // namespace validation
}  // namespace sis
