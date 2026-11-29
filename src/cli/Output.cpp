#include "cli/Output.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace sis {
namespace {

std::vector<std::string> toStrings(const Student& student) {
    return {std::to_string(student.id), student.name, student.surname,
            student.department, student.email};
}

}  // namespace

std::string formatStudentDetails(const Student& student) {
    std::ostringstream out;
    out << "ID:         " << student.id << '\n'
        << "Name:       " << student.name << '\n'
        << "Surname:    " << student.surname << '\n'
        << "Department: " << student.department << '\n'
        << "Email:      " << student.email << '\n'
        << "Created:    " << student.createdAt << '\n'
        << "Updated:    " << student.updatedAt << '\n';
    return out.str();
}

std::string formatStudentTable(const std::vector<Student>& students) {
    const std::vector<std::string> headers = {"ID", "NAME", "SURNAME", "DEPT",
                                              "EMAIL"};

    std::vector<std::vector<std::string>> rows;
    rows.reserve(students.size());
    for (const auto& student : students) {
        rows.push_back(toStrings(student));
    }

    std::vector<std::size_t> widths;
    widths.reserve(headers.size());
    for (std::size_t column = 0; column < headers.size(); ++column) {
        std::size_t width = headers[column].size();
        for (const auto& row : rows) {
            width = std::max(width, row[column].size());
        }
        widths.push_back(width);
    }

    std::ostringstream out;
    const auto writeRow = [&](const std::vector<std::string>& cells) {
        for (std::size_t column = 0; column < cells.size(); ++column) {
            out << std::left << std::setw(static_cast<int>(widths[column]))
                << cells[column];
            if (column + 1 < cells.size()) {
                out << "  ";
            }
        }
        out << '\n';
    };

    writeRow(headers);

    std::string separator;
    for (std::size_t column = 0; column < widths.size(); ++column) {
        separator.append(widths[column], '-');
        if (column + 1 < widths.size()) {
            separator.append("  ");
        }
    }
    out << separator << '\n';

    for (const auto& row : rows) {
        writeRow(row);
    }
    return out.str();
}

}  // namespace sis
