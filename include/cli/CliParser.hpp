#pragma once

#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace sis {

/// Thrown for malformed command-line usage.
class CliError : public std::runtime_error {
public:
    explicit CliError(const std::string& message)
        : std::runtime_error(message) {}
};

struct ParsedArgs {
    std::string command;
    std::map<std::string, std::string> options;
    std::vector<std::string> positionals;

    bool has(const std::string& name) const;
    std::optional<std::string> get(const std::string& name) const;
    std::string require(const std::string& name) const;
};

/// Parses argv into a command, options and positional arguments.
///
/// Supported forms: `--name value`, `--name=value`, flags (`--help`),
/// short `-h`, and `--` to stop option parsing.
ParsedArgs parseArguments(int argc, char* argv[]);

}  // namespace sis
