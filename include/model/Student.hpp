#pragma once

#include <string>

namespace sis {

/// A single student record as stored in the `students` table.
struct Student {
    long long id{0};
    std::string name;
    std::string surname;
    std::string department;
    std::string email;
    std::string createdAt;
    std::string updatedAt;

    /// "Name Surname" (used by the CLI output layer).
    std::string fullName() const;
};

}  // namespace sis
