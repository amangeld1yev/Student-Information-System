#include <exception>
#include <iostream>

#include "app/Application.hpp"
#include "app/Config.hpp"
#include "util/Logger.hpp"

int main(int argc, char* argv[]) {
    using namespace sis;

    try {
        const Config config = Config::fromEnvironment();
        Logger::instance().configure(config.logLevel, config.logFile);

        Application application(config);
        return application.run(argc, argv);
    } catch (const ConfigurationError& error) {
        std::cerr << "Configuration error: " << error.what() << "\n";
        return static_cast<int>(ExitCode::UsageError);
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << "\n";
        return static_cast<int>(ExitCode::RuntimeError);
    }
}
