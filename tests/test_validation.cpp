#include "test_framework.hpp"
#include "util/Validation.hpp"

using namespace sis;

SIS_TEST(validation_accepts_a_valid_student) {
    const Student student{1001, "Ali", "Yilmaz", "CSE", "ali@school.edu", "",
                          ""};
    validation::validateStudent(student);
}

SIS_TEST(validation_parse_id_accepts_padded_digits) {
    SIS_CHECK_EQ(validation::parseId(" 42 "), 42LL);
    SIS_CHECK_EQ(validation::parseId("000123"), 123LL);
}

SIS_TEST(validation_rejects_bad_ids) {
    SIS_CHECK_THROWS(validation::parseId("0"), ValidationError);
    SIS_CHECK_THROWS(validation::parseId("-5"), ValidationError);
    SIS_CHECK_THROWS(validation::parseId("12a"), ValidationError);
    SIS_CHECK_THROWS(validation::parseId(""), ValidationError);
    SIS_CHECK_THROWS(validation::parseId("9999999999999"), ValidationError);
}

SIS_TEST(validation_accepts_names_with_common_punctuation) {
    validation::validateName("Ali", "name");
    validation::validateName("Ayse Nur", "name");
    validation::validateName("Jean-Luc", "name");
    validation::validateName("O'Brien", "name");
}

SIS_TEST(validation_rejects_bad_names) {
    SIS_CHECK_THROWS(validation::validateName("", "name"), ValidationError);
    SIS_CHECK_THROWS(validation::validateName("-Ali", "name"), ValidationError);
    SIS_CHECK_THROWS(validation::validateName("Ali2", "name"), ValidationError);
    SIS_CHECK_THROWS(
        validation::validateName(std::string(51, 'a'), "name"),
        ValidationError);
}

SIS_TEST(validation_accepts_departments_in_any_case) {
    validation::validateDepartment("CSE");
    validation::validateDepartment("cse");
    validation::validateDepartment("EE2024");
}

SIS_TEST(validation_rejects_bad_departments) {
    SIS_CHECK_THROWS(validation::validateDepartment("C"), ValidationError);
    SIS_CHECK_THROWS(validation::validateDepartment("1CS"), ValidationError);
    SIS_CHECK_THROWS(validation::validateDepartment("CS E"), ValidationError);
    SIS_CHECK_THROWS(validation::validateDepartment("ABCDEFGHIJK"),
                     ValidationError);
}

SIS_TEST(validation_accepts_common_email_addresses) {
    validation::validateEmail("ali@school.edu");
    validation::validateEmail("ali.yilmaz+tag@mail.school.edu.tr");
    validation::validateEmail("a_b-c%d@example-domain.com");
}

SIS_TEST(validation_rejects_bad_email_addresses) {
    SIS_CHECK_THROWS(validation::validateEmail(""), ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("ali"), ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("ali@"), ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("@school.edu"), ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("ali@school"), ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("ali @school.edu"),
                     ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("ali..yilmaz@school.edu"),
                     ValidationError);
       SIS_CHECK_THROWS(validation::validateEmail(".ali@school.edu"),
                     ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("ali.@school.edu"),
                     ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("ali@-school.edu"),
                     ValidationError);
    SIS_CHECK_THROWS(validation::validateEmail("ali@school-.edu"),
                     ValidationError);
}

SIS_TEST(validation_normalizes_student_fields) {
    const Student raw{1, " Ali ", " Yilmaz ", " cse ", " ALI@School.EDU ", "",
                      ""};
    const Student normalized = validation::normalizeStudent(raw);

    SIS_CHECK_EQ(normalized.name, "Ali");
    SIS_CHECK_EQ(normalized.surname, "Yilmaz");
    SIS_CHECK_EQ(normalized.department, "CSE");
    SIS_CHECK_EQ(normalized.email, "ali@school.edu");
}

SIS_TEST(validation_trim_removes_surrounding_whitespace_only) {
    SIS_CHECK_EQ(validation::trim("  a b  "), "a b");
    SIS_CHECK_EQ(validation::trim("   "), "");
    SIS_CHECK_EQ(validation::trim("abc"), "abc");
}
