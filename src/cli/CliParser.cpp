#include "cli/CliParser.hpp"

#include <set>
#include <string>

namespace sis {
namespace {

const std::set<std::string> kValueOptions = {
    "id",       "name", "surname", "dept",  "department",
    "email",    "search", "limit",
};

const std::set<std::string> kFlagOptions = {"help", "version"};

std::string optionDisplay(const std::string& name) {
    return "--" + name;
}

}  // namespace

bool ParsedArgs::has(const std::string& name) const {
    return options.find(name) != options.end();
}

std::optional<std::string> ParsedArgs::get(const std::string& name) const {
    const auto it = options.find(name);
    if (it == options.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::string ParsedArgs::require(const std::string& name) const {
    const auto value = get(name);
    if (!value.has_value() || value->empty()) {
        throw CliError("Missing required option '" + optionDisplay(name) + "'.");
    }
    return *value;
}

ParsedArgs parseArguments(int argc, char* argv[]) {
    ParsedArgs parsed;
    bool endOfOptions = false;

    for (int index = 1; index < argc; ++index) {
        std::string token = (argv[index] != nullptr) ? argv[index] : "";

        if (!endOfOptions && token == "--") {
            endOfOptions = true;
            continue;
        }

        if (!endOfOptions && token.size() > 1 && token.front() == '-') {
            if (token == "-h") {
                token = "--help";
            }
            if (token.size() < 3 || token[1] != '-') {
                throw CliError("Unknown option '" + token +
                               "'. Run 'sis help' for usage.");
            }

            std::string name = token.substr(2);
            std::string value;
            bool hasInlineValue = false;
            const auto equals = name.find('=');
            if (equals != std::string::npos) {
                value = name.substr(equals + 1);
                name = name.substr(0, equals);
                hasInlineValue = true;
            }

            if (name.empty()) {
                throw CliError("Malformed option '" + token + "'.");
            }

            if (kFlagOptions.find(name) != kFlagOptions.end()) {
                if (hasInlineValue) {
                    throw CliError("Option '" + optionDisplay(name) +
                                   "' does not take a value.");
                }
                parsed.options[name] = "true";
                continue;
            }

            if (kValueOptions.find(name) == kValueOptions.end()) {
                throw CliError("Unknown option '" + optionDisplay(name) +
                               "'. Run 'sis help' for usage.");
            }

            if (!hasInlineValue) {
                if (index + 1 >= argc) {
                    throw CliError("Option '" + optionDisplay(name) +
                                   "' requires a value.");
                }
                const std::string next =
                    (argv[index + 1] != nullptr) ? argv[index + 1] : "";
                if (next.rfind("--", 0) == 0 || next == "-h") {
                    throw CliError("Option '" + optionDisplay(name) +
                                   "' requires a value.");
                }
                value = next;
                ++index;
            }

            if (parsed.options.find(name) != parsed.options.end()) {
                throw CliError("Option '" + optionDisplay(name) +
                               "' was specified more than once.");
            }
            parsed.options[name] = value;
            continue;
        }

        if (parsed.command.empty()) {
            parsed.command = token;
        } else {
            parsed.positionals.push_back(token);
        }
    }

    return parsed;
}

}  // namespace sis
