#include "test_framework.hpp"

#include <initializer_list>
#include <string>
#include <vector>

#include "cli/CliParser.hpp"

using namespace sis;

namespace {

ParsedArgs parseArgs(std::initializer_list<std::string> tokens) {
    std::vector<std::string> storage(tokens);
    std::vector<char*> argv;
    argv.reserve(storage.size());
    for (auto& token : storage) {
        argv.push_back(token.data());
    }
    return parseArguments(static_cast<int>(argv.size()), argv.data());
}

}  // namespace

SIS_TEST(cli_parses_command_and_options) {
    const ParsedArgs args =
        parseArgs({"sis", "add", "--id", "1001", "--name", "Ali"});

    SIS_CHECK_EQ(args.command, "add");
    SIS_CHECK(args.has("id"));
    SIS_CHECK_EQ(args.require("id"), "1001");
    SIS_CHECK_EQ(args.require("name"), "Ali");
    SIS_CHECK(args.positionals.empty());
}

SIS_TEST(cli_supports_equals_syntax) {
    const ParsedArgs args =
        parseArgs({"sis", "list", "--dept=CSE", "--limit=5"});

    SIS_CHECK_EQ(args.command, "list");
    SIS_CHECK_EQ(args.require("dept"), "CSE");
    SIS_CHECK_EQ(args.require("limit"), "5");
}

SIS_TEST(cli_rejects_unknown_option) {
    SIS_CHECK_THROWS(parseArgs({"sis", "list", "--colour", "blue"}), CliError);
}

SIS_TEST(cli_rejects_missing_option_value) {
    SIS_CHECK_THROWS(parseArgs({"sis", "add", "--id"}), CliError);
    SIS_CHECK_THROWS(parseArgs({"sis", "add", "--id", "--name", "Ali"}),
                     CliError);
}

SIS_TEST(cli_rejects_duplicate_option) {
    SIS_CHECK_THROWS(
        parseArgs({"sis", "add", "--id", "1", "--id", "2"}), CliError);
}

SIS_TEST(cli_supports_short_help_flag) {
    const ParsedArgs args = parseArgs({"sis", "-h"});
    SIS_CHECK(args.has("help"));
}

SIS_TEST(cli_stops_option_parsing_after_double_dash) {
    const ParsedArgs args = parseArgs({"sis", "list", "--", "--dept", "CSE"});
    SIS_CHECK_EQ(args.command, "list");
    SIS_CHECK(!args.has("dept"));
    SIS_CHECK_EQ(args.positionals.size(), 2U);
    SIS_CHECK_EQ(args.positionals.at(0), "--dept");
}

SIS_TEST(cli_require_throws_for_missing_option) {
    const ParsedArgs args = parseArgs({"sis", "get"});
    SIS_CHECK_THROWS(args.require("id"), CliError);
}

SIS_TEST(cli_collects_extra_positionals) {
    const ParsedArgs args = parseArgs({"sis", "help", "add"});
    SIS_CHECK_EQ(args.command, "help");
    SIS_CHECK_EQ(args.positionals.size(), 1U);
    SIS_CHECK_EQ(args.positionals.at(0), "add");
}
