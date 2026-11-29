#include "app/Config.hpp"

#include <cstdlib>
#include <cstring>
#include <string>

namespace sis {
namespace {

std::string envOr(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    if (value == nullptr || *value == '\0') {
        return fallback;
    }
    return std::string(value);
}

int envPositiveInt(const char* name, int fallback) {
    const char* value = std::getenv(name);
    if (value == nullptr || *value == '\0') {
        return fallback;
    }

    try {
        std::size_t consumed = 0;
        const std::string text(value);
        const int parsed = std::stoi(text, &consumed);
        if (consumed != text.size() || parsed <= 0) {
            throw std::invalid_argument("not a positive integer");
        }
        return parsed;
    } catch (const std::exception&) {
        throw ConfigurationError("Invalid value for " + std::string(name) +
                                 ": '" + value +
                                 "' (expected a positive integer).");
    }
}

void validatePort(const std::string& port) {
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(port, &consumed);
        if (consumed != port.size() || parsed < 1 || parsed > 65535) {
            throw std::invalid_argument("port out of range");
        }
    } catch (const std::exception&) {
        throw ConfigurationError("Invalid DB port '" + port +
                                 "' (expected a number between 1 and 65535).");
    }
}

}  // namespace

Config Config::fromEnvironment() {
    Config config;

    DbConfig& db = config.database;
    db.connectionString = envOr("DATABASE_URL", "");
    db.host = envOr("DB_HOST", "localhost");
    db.port = envOr("DB_PORT", "5432");
    db.dbname = envOr("DB_NAME", envOr("POSTGRES_DB", "sis"));
    db.user = envOr("DB_USER", envOr("POSTGRES_USER", "sis"));
    db.password = envOr("DB_PASSWORD", envOr("POSTGRES_PASSWORD", ""));
    db.connectAttempts = envPositiveInt("SIS_DB_CONNECT_ATTEMPTS", 10);
    db.connectDelayMs = envPositiveInt("SIS_DB_CONNECT_DELAY_MS", 1000);

    if (db.connectionString.empty()) {
        validatePort(db.port);
    }

    const std::string level = envOr("SIS_LOG_LEVEL", "info");
    const auto parsedLevel = Logger::parseLevel(level);
    if (!parsedLevel.has_value()) {
        throw ConfigurationError(
            "Invalid SIS_LOG_LEVEL '" + level +
            "' (expected debug, info, warn or error).");
    }
    config.logLevel = *parsedLevel;
    config.logFile = envOr("SIS_LOG_FILE", "");

    return config;
}

}  // namespace sis
