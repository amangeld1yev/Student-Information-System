#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include <pqxx/pqxx>

namespace sis {

/// Raised when a connection cannot be established or the connection is lost.
class DatabaseError : public std::runtime_error {
public:
    explicit DatabaseError(const std::string& message)
        : std::runtime_error(message) {}
};

struct DbConfig {
    std::string host{"localhost"};
    std::string port{"5432"};
    std::string dbname{"sis"};
    std::string user{"sis"};
    std::string password;

    /// When set (for example in CI), this libpq URI/keyword string is used
    /// verbatim and the individual fields above are ignored.
    std::string connectionString;

    int connectAttempts{10};
    int connectDelayMs{1000};

    std::string toConnectionString() const;
};

/// Owns a single libpqxx connection and provides a transaction helper.
class Database {
public:
    explicit Database(const DbConfig& config);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    pqxx::connection& connection();
    bool isOpen() const;

    /// Runs `fn` inside a transaction. Commits on success, aborts and
    /// rethrows on any exception (rollback).
    template <typename Fn>
    auto withTransaction(Fn&& fn) -> decltype(fn(std::declval<pqxx::work&>())) {
        pqxx::work txn(connection());
        try {
            auto result = fn(txn);
            txn.commit();
            return result;
        } catch (...) {
            try {
                txn.abort();
            } catch (...) {
                // The original exception is more informative; keep it.
            }
            throw;
        }
    }

private:
    DbConfig config_;
    std::unique_ptr<pqxx::connection> connection_;
};

}  // namespace sis
