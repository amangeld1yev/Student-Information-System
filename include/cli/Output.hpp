#pragma once

#include <string>
#include <vector>

#include "model/Student.hpp"

namespace sis {

/// Human-readable multi-line representation. Returned text ends with '\n'.
std::string formatStudentDetails(const Student& student);

/// Aligned table with a header row. Returned text ends with '\n'.
std::string formatStudentTable(const std::vector<Student>& students);

}  // namespace sis
