#include "util/Validation.hpp"

#include <algorithm>
#include <cctype>
#include <regex>
#include <string>

namespace sis {
namespace validation {
namespace {

bool isAsciiLetter(char ch) {
    return std::isalpha(static_cast<unsigned char>(ch)) != 0;
}

bool isAsciiDigit(char ch) {
    return std::isdigit(static_cast<unsigned char>(ch)) != 0;
}

bool isNonAsciiByte(char ch) {
    return static_cast<unsigned char>(ch) >= 0x80;
}

std::string quote(const std::string& value) {
    return "'" + value + "'";
}

}  // namespace

std::string trim(const std::string& value) {
    const auto first = std::find_if_not(value.begin(), value.end(), [](char ch) {
        return std::isspace(static_cast<unsigned char>(ch)) != 0;
    });
    const auto last = std::find_if_not(value.rbegin(), value.rend(), [](char ch) {
                          return std::isspace(static_cast<unsigned char>(ch)) != 0;
                      }).base();
    if (first >= last) {
        return {};
    }
    return std::string(first, last);
}

std::string toUpperAscii(const std::string& value) {
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(), [](char ch) {
        if (ch >= 'a' && ch <= 'z') {
            return static_cast<char>(ch - 'a' + 'A');
        }
        return ch;
    });
    return result;
}

std::string toLowerAscii(const std::string& value) {
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(), [](char ch) {
        if (ch >= 'A' && ch <= 'Z') {
            return static_cast<char>(ch - 'A' + 'a');
        }
        return ch;
    });
    return result;
}

long long parseId(const std::string& value) {
    const std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw ValidationError("Student id is required.");
    }
    if (cleaned.size() > 12) {
        throw ValidationError("Invalid id " + quote(value) +
                              ": id must have at most 12 digits.");
    }
    for (const char ch : cleaned) {
        if (!isAsciiDigit(ch)) {
            throw ValidationError("Invalid id " + quote(value) +
                                  ": id must contain digits only.");
        }
    }

    long long id = 0;
    try {
        id = std::stoll(cleaned);
    } catch (const std::exception&) {
        throw ValidationError("Invalid id " + quote(value) +
                              ": value is out of range.");
    }
    validateId(id);
    return id;
}

void validateId(long long id) {
    if (id <= 0) {
        throw ValidationError("Invalid id: id must be a positive integer.");
    }
    if (id > kMaxStudentId) {
        throw ValidationError("Invalid id: id must be smaller than " +
                              std::to_string(kMaxStudentId + 1) + ".");
    }
}

void validateName(const std::string& value, const std::string& field) {
    const std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw ValidationError("Invalid " + field + ": value must not be empty.");
    }
    if (cleaned.size() > kMaxNameLength) {
        throw ValidationError("Invalid " + field + ": value must have at most " +
                              std::to_string(kMaxNameLength) + " characters.");
    }
    if (!isAsciiLetter(cleaned.front()) && !isNonAsciiByte(cleaned.front())) {
        throw ValidationError("Invalid " + field + " " + quote(value) +
                              ": value must start with a letter.");
    }
    for (const char ch : cleaned) {
        if (isNonAsciiByte(ch) || isAsciiLetter(ch) || ch == ' ' || ch == '-' ||
            ch == '\'') {
            continue;
        }
        throw ValidationError("Invalid " + field + " " + quote(value) +
                              ": only letters, spaces, '-' and ''' are allowed.");
    }
}

void validateDepartment(const std::string& value) {
    const std::string cleaned = trim(value);
    if (cleaned.size() < 2 || cleaned.size() > kMaxDepartmentLength) {
        throw ValidationError("Invalid department " + quote(value) +
                              ": value must have 2 to " +
                              std::to_string(kMaxDepartmentLength) +
                              " characters.");
    }
    if (!isAsciiLetter(cleaned.front())) {
        throw ValidationError("Invalid department " + quote(value) +
                              ": value must start with a letter.");
    }
    for (const char ch : cleaned) {
        if (!isAsciiLetter(ch) && !isAsciiDigit(ch)) {
            throw ValidationError("Invalid department " + quote(value) +
                                  ": only letters and digits are allowed.");
        }
    }
}

void validateEmail(const std::string& value) {
    const std::string cleaned = trim(value);
    if (cleaned.empty()) {
        throw ValidationError("Email is required.");
 }
    if (cleaned.size() > kMaxEmailLength) {
        throw ValidationError("Invalid email: value must have at most " +
                              std::to_string(kMaxEmailLength) + " characters.");
    }

    // Deliberately simple: one '@', a dot in the domain and a 2+ letter TLD.
    static const std::regex pattern(
        R"(^[A-Za-z0-9_%+\-]+(\.[A-Za-z0-9_%+\-]+)*@([A-Za-z0-9]([A-Za-z0-9\-]*[A-Za-z0-9])?\.)+[A-Za-z]{2,}$)",
        std::regex::ECMAScript);
    if (!std::regex_match(cleaned, pattern) ||
        cleaned.find("..") != std::string::npos) {
        throw ValidationError("Invalid email " + quote(value) +
                              ": expected format name@example.com.");
    }
}

Student normalizeStudent(Student student) {
    student.name = trim(student.name);
    student.surname = trim(student.surname);
    student.department = toUpperAscii(trim(student.department));
    student.email = toLowerAscii(trim(student.email));
    return student;
}

void validateStudent(const Student& student) {
    validateId(student.id);
    validateName(student.name, "name");
    validateName(student.surname, "surname");
    validateDepartment(student.department);
    validateEmail(student.email);
}

}  // namespace validation
}  // namespace sis
