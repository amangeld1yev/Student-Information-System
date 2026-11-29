#include "db/Database.hpp"

#include <chrono>
#include <sstream>
#include <string>
#include <thread>

#include "util/Logger.hpp"

namespace sis {
namespace {

/// Quotes a libpq connection-string value.
std::string quoteConnValue(const std::string& value) {
    std::string result;
    result.reserve(value.size() + 2);
    result.push_back('\'');
    for (const char ch : value) {
        if (ch == '\\' || ch == '\'') {
            result.push_back('\\');
        }
        result.push_back(ch);
    }
    result.push_back('\'');
    return result;
}

std::string describeTarget(const DbConfig& config) {
    if (!config.connectionString.empty()) {
        return "DATABASE_URL";
    }
    return config.host + ":" + config.port + "/" + config.dbname;
}

}  // namespace

std::string DbConfig::toConnectionString() const {
    if (!connectionString.empty()) {
        return connectionString;
    }

    std::ostringstream out;
    out << "host=" << quoteConnValue(host)
        << " port=" << quoteConnValue(port)
        << " dbname=" << quoteConnValue(dbname)
        << " user=" << quoteConnValue(user);
    if (!password.empty()) {
        out << " password=" << quoteConnValue(password);
    }
    out << " connect_timeout=5 application_name=sis";
    return out.str();
}

Database::Database(const DbConfig& config) : config_(config) {
    const std::string conninfo = config_.toConnectionString();
    const std::string target = describeTarget(config_);

    std::string lastError = "unknown error";
    for (int attempt = 1; attempt <= config_.connectAttempts; ++attempt) {
        try {
            connection_ = std::make_unique<pqxx::connection>(conninfo);
            if (connection_->is_open()) {
                Logger::instance().info("Connected to PostgreSQL (" + target +
                                        ").");
                return;
            }
            lastError = "connection is not open";
        } catch (const std::exception& error) {
            lastError = error.what();
            connection_.reset();
        }

        if (attempt < config_.connectAttempts) {
            Logger::instance().warn(
                "PostgreSQL connection attempt " + std::to_string(attempt) +
                "/" + std::to_string(config_.connectAttempts) +
                " failed: " + lastError + ". Retrying in " +
                std::to_string(config_.connectDelayMs) + " ms...");
            std::this_thread::sleep_for(
                std::chrono::milliseconds(config_.connectDelayMs));
        }
    }

    throw DatabaseError("Could not connect to PostgreSQL (" + target +
                        ") after " + std::to_string(config_.connectAttempts) +
                        " attempt(s). Last error: " + lastError);
}

Database::~Database() = default;

pqxx::connection& Database::connection() {
    if (!connection_) {
        throw DatabaseError("Database connection has not been established.");
    }
    return *connection_;
}

bool Database::isOpen() const {
    return connection_ != nullptr && connection_->is_open();
}

}  // namespace sis
