#pragma once

#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace sistest {

struct TestCase {
    std::string name;
    std::function<void()> function;
};

class Failure : public std::runtime_error {
public:
    explicit Failure(const std::string& message) : std::runtime_error(message) {}
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> function) {
        registry().push_back(TestCase{name, std::move(function)});
    }
};

template <typename T>
std::string toText(const T& value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

[[noreturn]] inline void fail(const std::string& message,
                              const char* file,
                              int line) {
    throw Failure(std::string(file) + ":" + std::to_string(line) + ": " +
                  message);
}

inline int runAll() {
    int failed = 0;
    for (const auto& test : registry()) {
        try {
            test.function();
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "[FAIL] " << test.name << ": " << error.what() << '\n';
        } catch (...) {
            ++failed;
            std::cout << "[FAIL] " << test.name << ": unknown exception\n";
        }
    }

    const int total = static_cast<int>(registry().size());
    std::cout << "\n" << (total - failed) << "/" << total << " tests passed.\n";
    return failed == 0 ? 0 : 1;
}

}  // namespace sistest

#define SIS_TEST(name)                                                     \
    static void name();                                                    \
    static const ::sistest::Registrar name##_registrar(#name, name);       \
    static void name()

#define SIS_CHECK(condition)                                               \
    do {                                                                   \
        if (!(condition)) {                                                \
            ::sistest::fail("expected: " #condition, __FILE__, __LINE__);  \
        }                                                                  \
    } while (false)

#define SIS_CHECK_EQ(actual, expected)                                     \
    do {                                                                   \
        const auto& actualValue = (actual);                                \
        const auto& expectedValue = (expected);                            \
        if (!(actualValue == expectedValue)) {                             \
            ::sistest::fail(                                               \
                "expected " #actual " == " #expected ", got '" +           \
                    ::sistest::toText(actualValue) + "' vs '" +            \
                    ::sistest::toText(expectedValue) + "'",                \
                __FILE__, __LINE__);                                       \
        }                                                                  \
    } while (false)

#define SIS_CHECK_THROWS(expression, exceptionType)                        \
    do {                                                                   \
        bool caught = false;                                               \
        try {                                                              \
            (void)(expression);                                            \
        } catch (const exceptionType&) {                                   \
            caught = true;                                                 \
        } catch (...) {                                                    \
        }                                                                  \
        if (!caught) {                                                     \
            ::sistest::fail("expected " #expression " to throw " #exceptionType, \
                            __FILE__, __LINE__);                           \
        }                                                                  \
    } while (false)
