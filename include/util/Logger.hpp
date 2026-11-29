#pragma once

#include <fstream>
#include <mutex>
#include <optional>
#include <string>

namespace sis {

enum class LogLevel { Debug = 0, Info = 1, Warn = 2, Error = 3 };

/// Process-wide logger.
///
/// Log records are written to stderr (so CLI output on stdout stays clean)
/// and, when configured, appended to a log file.
class Logger {
public:
    static Logger& instance();

    void configure(LogLevel level, const std::string& filePath = "");
    void setLevel(LogLevel level);
    LogLevel level() const;

    void log(LogLevel level, const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);

    static std::string levelToString(LogLevel level);
    static std::optional<LogLevel> parseLevel(const std::string& value);

    /// Pure formatting helper, exposed for unit tests.
    static std::string formatLine(LogLevel level,
                                  const std::string& message,
                                  const std::string& timestamp);

private:
    Logger() = default;
    static std::string currentTimestamp();

    mutable std::mutex mutex_;
    LogLevel minLevel_{LogLevel::Info};
    std::ofstream file_;
};

}  // namespace sis
