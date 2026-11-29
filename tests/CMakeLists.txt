add_executable(sis_unit_tests
    test_main.cpp
    test_cli_parser.cpp
    test_logger.cpp
    test_output.cpp
    test_student.cpp
    test_validation.cpp
)

target_link_libraries(sis_unit_tests PRIVATE sis_core)
sis_enable_warnings(sis_unit_tests)

add_test(NAME unit COMMAND sis_unit_tests)

add_executable(sis_integration_tests
    integration/test_repository.cpp
)

target_link_libraries(sis_integration_tests PRIVATE sis_core)
sis_enable_warnings(sis_integration_tests)

add_test(NAME integration COMMAND sis_integration_tests)
set_tests_properties(integration PROPERTIES TIMEOUT 120)
