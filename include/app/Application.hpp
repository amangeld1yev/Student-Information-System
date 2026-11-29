#pragma once

#include <memory>
#include <string>

#include "app/Config.hpp"
#include "cli/CliParser.hpp"
#include "db/Database.hpp"
#include "repository/StudentRepository.hpp"

namespace sis {

enum class ExitCode : int {
    Success = 0,
    RuntimeError = 1,
    UsageError = 2,
    NotFound = 3,
    DatabaseError = 4,
};

class Application {
public:
    explicit Application(Config config);

    /// Runs one CLI invocation and returns the process exit code.
    int run(int argc, char* argv[]);

private:
    int dispatch(const ParsedArgs& args);

    int commandAdd(const ParsedArgs& args);
    int commandList(const ParsedArgs& args);
    int commandGet(const ParsedArgs& args);
    int commandUpdate(const ParsedArgs& args);
    int commandDelete(const ParsedArgs& args);

    StudentRepository& repository();
    static void printHelp();
    static void printCommandHelp(const std::string& command);
    static void printVersion();

    Config config_;
    std::unique_ptr<Database> database_;
    std::unique_ptr<StudentRepository> repository_;
};

}  // namespace sis
