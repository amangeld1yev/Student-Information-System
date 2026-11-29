#include "test_framework.hpp"

#include <string>
#include <vector>

#include "cli/Output.hpp"

using namespace sis;

namespace {

Student makeStudent(long long id,
                    const std::string& name,
                    const std::string& department,
                    const std::string& email) {
    Student student;
    student.id = id;
    student.name = name;
    student.surname = "Yilmaz";
    student.department = department;
    student.email = email;
    student.createdAt = "2025-11-25 10:00:00+00";
    student.updatedAt = "2025-11-25 10:00:00+00";
    return student;
}

}  // namespace

SIS_TEST(output_formats_student_details) {
    const std::string text =
        formatStudentDetails(makeStudent(1001, "Ali", "CSE", "ali@school.edu"));

    SIS_CHECK(text.find("ID:         1001") != std::string::npos);
    SIS_CHECK(text.find("Name:       Ali") != std::string::npos);
    SIS_CHECK(text.find("Department: CSE") != std::string::npos);
    SIS_CHECK(text.find("Email:      ali@school.edu") != std::string::npos);
}

SIS_TEST(output_formats_table_with_header_and_rows) {
    const std::vector<Student> students = {
        makeStudent(1001, "Ali", "CSE", "ali@school.edu"),
        makeStudent(1002, "Ayse", "EE", "ayse@school.edu"),
    };

    const std::string text = formatStudentTable(students);
    SIS_CHECK(text.find("ID") != std::string::npos);
    SIS_CHECK(text.find("SURNAME") != std::string::npos);
    SIS_CHECK(text.find("1001") != std::string::npos);
    SIS_CHECK(text.find("ayse@school.edu") != std::string::npos);
    SIS_CHECK(text.find("-----") != std::string::npos);
}

SIS_TEST(output_table_aligns_columns) {
    const std::vector<Student> students = {
        makeStudent(1, "A", "CSE", "a@school.edu"),
        makeStudent(123456, "LongerName", "CSE", "longer@school.edu"),
    };

    const std::string text = formatStudentTable(students);
    const std::size_t firstLineEnd = text.find('\n');
    const std::size_t secondLineStart = firstLineEnd + 1;
    const std::size_t secondLineEnd = text.find('\n', secondLineStart);

    SIS_CHECK(firstLineEnd != std::string::npos);
    SIS_CHECK(secondLineEnd != std::string::npos);
    SIS_CHECK_EQ(secondLineEnd - secondLineStart, firstLineEnd);
}
