#include "test_framework.hpp"

#include <cstdio>
#include <fstream>
#include <string>

#include "util/Logger.hpp"

using namespace sis;

SIS_TEST(logger_parses_level_names_case_insensitively) {
    SIS_CHECK(Logger::parseLevel("debug") == LogLevel::Debug);
    SIS_CHECK(Logger::parseLevel("INFO") == LogLevel::Info);
    SIS_CHECK(Logger::parseLevel("warning") == LogLevel::Warn);
    SIS_CHECK(Logger::parseLevel("Error") == LogLevel::Error);
}

SIS_TEST(logger_rejects_unknown_level_names) {
    SIS_CHECK(!Logger::parseLevel("verbose").has_value());
    SIS_CHECK(!Logger::parseLevel("").has_value());
}

SIS_TEST(logger_formats_levels_and_lines) {
    SIS_CHECK_EQ(Logger::levelToString(LogLevel::Debug), "DEBUG");
    SIS_CHECK_EQ(Logger::levelToString(LogLevel::Warn), "WARN");

    const std::string line = Logger::formatLine(
        LogLevel::Warn, "disk almost full", "2024-01-02T03:04:05Z");
    SIS_CHECK_EQ(line, "2024-01-02T03:04:05Z [WARN] disk almost full");
}

SIS_TEST(logger_writes_records_to_a_file) {
    const std::string path = "sis_logger_test.log";
    std::remove(path.c_str());

    Logger::instance().configure(LogLevel::Debug, path);
    Logger::instance().info("student created");
    Logger::instance().debug("debug details");
    Logger::instance().configure(LogLevel::Info);

    std::ifstream input(path);
    SIS_CHECK(input.is_open());

    std::string contents;
    std::string line;
    while (std::getline(input, line)) {
        contents += line;
        contents += '\n';
    }
    input.close();
    std::remove(path.c_str());

    SIS_CHECK(contents.find("[INFO] student created") != std::string::npos);
    SIS_CHECK(contents.find("[DEBUG] debug details") != std::string::npos);
}

SIS_TEST(logger_respects_minimum_level) {
    const std::string path = "sis_logger_level_test.log";
    std::remove(path.c_str());

    Logger::instance().configure(LogLevel::Warn, path);
    Logger::instance().info("should not be logged");
    Logger::instance().error("should be logged");
    Logger::instance().configure(LogLevel::Info);

    std::ifstream input(path);
    std::string contents;
    std::string line;
    while (std::getline(input, line)) {
        contents += line;
        contents += '\n';
    }
    input.close();
    std::remove(path.c_str());

    SIS_CHECK(contents.find("should not be logged") == std::string::npos);
    SIS_CHECK(contents.find("should be logged") != std::string::npos);
}
