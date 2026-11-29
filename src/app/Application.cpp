#include "app/Application.hpp"

#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/Version.hpp"
#include "cli/Output.hpp"
#include "util/Logger.hpp"
#include "util/Validation.hpp"

namespace sis {
namespace {

std::string requireDepartment(const ParsedArgs& args) {
    if (args.has("dept") && args.has("department")) {
        throw CliError("Use either '--dept' or '--department', not both.");
    }
    const auto value = args.get("dept").has_value() ? args.get("dept")
                                                    : args.get("department");
    if (!value.has_value() || value->empty()) {
        throw CliError("Missing required option '--dept'.");
    }
    return *value;
}

std::optional<std::string> departmentOption(const ParsedArgs& args) {
    if (args.has("dept") && args.has("department")) {
        throw CliError("Use either '--dept' or '--department', not both.");
    }
    if (const auto value = args.get("dept")) {
        return value;
    }
    return args.get("department");
}

int parseLimit(const std::string& value) {
    int limit = 0;
    std::size_t consumed = 0;
    try {
        limit = std::stoi(value, &consumed);
    } catch (const std::exception&) {
        throw ValidationError("Invalid limit '" + value +
                              "': expected a number between 1 and 1000.");
    }
    if (consumed != value.size() || limit < 1 || limit > 1000) {
        throw ValidationError("Invalid limit '" + value +
                              "': expected a number between 1 and 1000.");
    }
    return limit;
}

}  // namespace

Application::Application(Config config) : config_(std::move(config)) {}

int Application::run(int argc, char* argv[]) {
    try {
        const ParsedArgs args = parseArguments(argc, argv);
        Logger::instance().debug("Command: '" + args.command + "'");

        if (args.has("help")) {
            if (args.command.empty() || args.command == "help") {
                printHelp();
            } else {
                printCommandHelp(args.command);
            }
            return static_cast<int>(ExitCode::Success);
        }

        if (args.has("version") || args.command == "version") {
            printVersion();
            return static_cast<int>(ExitCode::Success);
        }

        if (args.command == "help") {
            if (args.positionals.empty()) {
                printHelp();
            } else {
                printCommandHelp(args.positionals.front());
            }
            return static_cast<int>(ExitCode::Success);
        }

        if (args.command.empty()) {
            printHelp();
            return static_cast<int>(ExitCode::UsageError);
        }

        return dispatch(args);
    } catch (const CliError& error) {
        Logger::instance().error(std::string("CLI error: ") + error.what());
        std::cerr << "Error: " << error.what() << "\n"
                  << "Run 'sis help' for usage.\n";
        return static_cast<int>(ExitCode::UsageError);
    } catch (const ValidationError& error) {
        Logger::instance().error(std::string("Validation error: ") +
                                 error.what());
        std::cerr << "Error: " << error.what() << "\n";
        return static_cast<int>(ExitCode::UsageError);
    } catch (const DuplicateEmailError& error) {
        Logger::instance().error(std::string("Duplicate email: ") +
                                 error.what());
        std::cerr << "Error: " << error.what() << "\n";
        return static_cast<int>(ExitCode::RuntimeError);
    } catch (const DatabaseError& error) {
        Logger::instance().error(std::string("Database error: ") +
                                 error.what());
        std::cerr << "Database error: " << error.what() << "\n";
        return static_cast<int>(ExitCode::DatabaseError);
    } catch (const RepositoryError& error) {
        Logger::instance().error(std::string("Repository error: ") +
                                 error.what());
        std::cerr << "Error: " << error.what() << "\n";
        return static_cast<int>(ExitCode::RuntimeError);
    } catch (const std::exception& error) {
        Logger::instance().error(std::string("Unexpected error: ") +
                                 error.what());
        std::cerr << "Unexpected error: " << error.what() << "\n";
        return static_cast<int>(ExitCode::RuntimeError);
    }
}

int Application::dispatch(const ParsedArgs& args) {
    if (args.command == "add") {
        return commandAdd(args);
    }
    if (args.command == "list") {
        return commandList(args);
    }
    if (args.command == "get") {
        return commandGet(args);
    }
    if (args.command == "update") {
        return commandUpdate(args);
    }
    if (args.command == "delete") {
        return commandDelete(args);
    }
    throw CliError("Unknown command '" + args.command + "'.");
}

int Application::commandAdd(const ParsedArgs& args) {
    Student student;
    student.id = validation::parseId(args.require("id"));
    student.name = args.require("name");
    student.surname = args.require("surname");
    student.department = requireDepartment(args);
    student.email = args.require("email");

    student = validation::normalizeStudent(std::move(student));
    validation::validateStudent(student);

    const Student created = repository().create(student);
    Logger::instance().info("Created student " +
                            std::to_string(created.id) + " (" +
                            created.email + ").");
    std::cout << "Student created successfully.\n"
              << formatStudentDetails(created);
    return static_cast<int>(ExitCode::Success);
}

int Application::commandList(const ParsedArgs& args) {
    ListOptions options;
    if (const auto department = departmentOption(args)) {
        const std::string normalized =
            validation::toUpperAscii(validation::trim(*department));
        validation::validateDepartment(normalized);
        options.department = normalized;
    }
    if (const auto search = args.get("search")) {
        options.search = validation::trim(*search);
        if (options.search.size() > 100) {
            throw ValidationError(
                "Invalid search: value must have at most 100 characters.");
        }
    }
    if (const auto limit = args.get("limit")) {
        options.limit = parseLimit(*limit);
    }

    const std::vector<Student> students = repository().list(options);
    if (students.empty()) {
        std::cout << "No students found.\n";
        Logger::instance().info("Listed 0 students.");
        return static_cast<int>(ExitCode::Success);
    }

    std::cout << formatStudentTable(students)
              << students.size() << " student(s) listed.\n";
    Logger::instance().info("Listed " + std::to_string(students.size()) +
                            " student(s).");
    return static_cast<int>(ExitCode::Success);
}

int Application::commandGet(const ParsedArgs& args) {
    const long long id = validation::parseId(args.require("id"));
    const auto student = repository().findById(id);
    if (!student.has_value()) {
        std::cerr << "Error: student " << id << " was not found.\n";
        Logger::instance().warn("Student " + std::to_string(id) +
                                " was not found.");
        return static_cast<int>(ExitCode::NotFound);
    }

    std::cout << formatStudentDetails(*student);
    return static_cast<int>(ExitCode::Success);
}

int Application::commandUpdate(const ParsedArgs& args) {
    const long long id = validation::parseId(args.require("id"));

    StudentPatch patch;
    if (const auto name = args.get("name")) {
        patch.name = validation::trim(*name);
    }
    if (const auto surname = args.get("surname")) {
        patch.surname = validation::trim(*surname);
    }
    if (const auto department = departmentOption(args)) {
        patch.department = validation::toUpperAscii(validation::trim(*department));
    }
    if (const auto email = args.get("email")) {
        patch.email = validation::toLowerAscii(validation::trim(*email));
    }

    if (patch.empty()) {
        throw CliError(
            "update requires at least one of --name, --surname, --dept or "
            "--email.");
    }

    if (patch.name.has_value()) {
        validation::validateName(*patch.name, "name");
    }
    if (patch.surname.has_value()) {
        validation::validateName(*patch.surname, "surname");
    }
    if (patch.department.has_value()) {
        validation::validateDepartment(*patch.department);
    }
    if (patch.email.has_value()) {
        validation::validateEmail(*patch.email);
    }

    const auto updated = repository().update(id, patch);
    if (!updated.has_value()) {
        std::cerr << "Error: student " << id << " was not found.\n";
        Logger::instance().warn("Could not update student " +
                                std::to_string(id) + ": not found.");
        return static_cast<int>(ExitCode::NotFound);
    }

    Logger::instance().info("Updated student " + std::to_string(id) + ".");
    std::cout << "Student updated successfully.\n"
              << formatStudentDetails(*updated);
    return static_cast<int>(ExitCode::Success);
}

int Application::commandDelete(const ParsedArgs& args) {
    const long long id = validation::parseId(args.require("id"));
    if (!repository().remove(id)) {
        std::cerr << "Error: student " << id << " was not found.\n";
        Logger::instance().warn("Could not delete student " +
                                std::to_string(id) + ": not found.");
        return static_cast<int>(ExitCode::NotFound);
    }

    Logger::instance().info("Deleted student " + std::to_string(id) + ".");
    std::cout << "Student " << id << " deleted successfully.\n";
    return static_cast<int>(ExitCode::Success);
}

StudentRepository& Application::repository() {
    if (!repository_) {
        database_ = std::make_unique<Database>(config_.database);
        repository_ = std::make_unique<StudentRepository>(*database_);
    }
    return *repository_;
}

void Application::printHelp() {
    std::cout <<
        "Student Information System (sis) " << kVersion << "\n"
        "\n"
        "Usage:\n"
        "  sis <command> [options]\n"
        "\n"
        "Commands:\n"
        "  add       Add a new student\n"
        "  list      List students (optional --dept, --search, --limit)\n"
        "  get       Show one student by id\n"
        "  update    Update one or more fields of a student\n"
        "  delete    Delete a student by id\n"
        "  help      Show this help or help for one command\n"
        "  version   Show the application version\n"
        "\n"
        "Global options:\n"
        "  -h, --help       Show help\n"
        "  --version        Show version\n"
        "\n"
        "Examples:\n"
        "  sis add --id 1001 --name Ali --surname Yilmaz --dept CSE \\\n"
        "          --email ali@school.edu\n"
        "  sis list\n"
        "  sis list --dept CSE --limit 20\n"
        "  sis get --id 1001\n"
        "  sis update --id 1001 --email ali.yilmaz@school.edu\n"
        "  sis delete --id 1001\n";
}

void Application::printCommandHelp(const std::string& command) {
    if (command == "add") {
        std::cout <<
            "Usage: sis add --id ID --name NAME --surname SURNAME "
            "--dept DEPT --email EMAIL\n"
            "\n"
            "Adds a new student. All options are required.\n"
            "  --id        Positive integer, up to 12 digits\n"
            "  --name      Letters, spaces, '-' and ''' (max 50)\n"
            "  --surname   Letters, spaces, '-' and ''' (max 50)\n"
            "  --dept      2-10 letters/digits (stored in upper case)\n"
            "  --email     Valid e-mail address (stored in lower case)\n";
        return;
    }
    if (command == "list") {
        std::cout <<
            "Usage: sis list [--dept DEPT] [--search TEXT] [--limit N]\n"
            "\n"
            "Lists students ordered by id. All filters are optional.\n"
            "  --dept      Filter by department\n"
            "  --search    Case-insensitive search in name, surname, email\n"
            "  --limit     Maximum number of rows (1-1000, default 100)\n";
        return;
    }
    if (command == "get") {
        std::cout << "Usage: sis get --id ID\n";
        return;
    }
    if (command == "update") {
        std::cout <<
            "Usage: sis update --id ID [--name NAME] [--surname SURNAME] "
            "[--dept DEPT] [--email EMAIL]\n"
            "\n"
            "Updates only the fields that are provided. At least one field\n"
            "besides --id is required.\n";
        return;
    }
    if (command == "delete") {
        std::cout << "Usage: sis delete --id ID\n";
        return;
    }
    if (command == "help" || command == "version") {
        printHelp();
        return;
    }
    throw CliError("Unknown command '" + command + "'.");
}

void Application::printVersion() {
    std::cout << "sis " << kVersion << "\n";
}

}  // namespace sis
