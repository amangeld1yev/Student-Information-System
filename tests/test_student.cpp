#include "test_framework.hpp"

#include <string>

#include "model/Student.hpp"

using namespace sis;

SIS_TEST(student_full_name_joins_first_and_last_name) {
    Student student;
    student.name = "Ali";
    student.surname = "Yilmaz";
    SIS_CHECK_EQ(student.fullName(), "Ali Yilmaz");
}

SIS_TEST(student_full_name_handles_missing_parts) {
    Student student;
    student.surname = "Yilmaz";
    SIS_CHECK_EQ(student.fullName(), "Yilmaz");

    student.name = "Ali";
    student.surname.clear();
    SIS_CHECK_EQ(student.fullName(), "Ali");
}
