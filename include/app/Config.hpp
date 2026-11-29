#pragma once

#include <stdexcept>
#include <string>

#include "db/Database.hpp"
#include "util/Logger.hpp"

namespace sis {

/// Raised when environment variables contain invalid values.
class ConfigurationError : public std::runtime_error {
public:
    explicit ConfigurationError(const std::string& message)
        : std::runtime_error(message) {}
};

struct Config {
    DbConfig database;
    LogLevel logLevel{LogLevel::Info};
    std::string logFile;

    /// Reads configuration from environment variables (see .env.example).
    static Config fromEnvironment();
};

}  // namespace sis
