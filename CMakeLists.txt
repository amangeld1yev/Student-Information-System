cmake_minimum_required(VERSION 3.16)

project(sis
    VERSION 1.0.0
    DESCRIPTION "Student Information System CLI with PostgreSQL"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(SIS_BUILD_TESTS "Build unit and integration tests" ON)

# libpqxx is available either through pkg-config or through its CMake package.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(PQXX QUIET IMPORTED_TARGET libpqxx)
endif()

if(PQXX_FOUND)
    set(SIS_PQXX_TARGET PkgConfig::PQXX)
else()
    find_package(libpqxx 7.0 REQUIRED)
    set(SIS_PQXX_TARGET libpqxx::pqxx)
endif()

function(sis_enable_warnings target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow)
    endif()
endfunction()

add_library(sis_core STATIC
    src/app/Application.cpp
    src/app/Config.cpp
    src/cli/CliParser.cpp
    src/cli/Output.cpp
    src/db/Database.cpp
    src/model/Student.cpp
    src/repository/StudentRepository.cpp
    src/util/Logger.cpp
    src/util/Validation.cpp
)

target_include_directories(sis_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include)

target_link_libraries(sis_core PUBLIC ${SIS_PQXX_TARGET})

sis_enable_warnings(sis_core)

add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)
sis_enable_warnings(sis)

install(TARGETS sis RUNTIME DESTINATION bin)

if(SIS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
