#ifndef GAME2D_TESTS_TEST_SUPPORT_HPP_
#define GAME2D_TESTS_TEST_SUPPORT_HPP_

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace game2d {
namespace test {

struct TestCase {
    std::string name;
    void (*run)();
};

inline std::vector<TestCase>& Registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int& FailureCount() {
    static int failures = 0;
    return failures;
}

inline void RecordFailure(const char* file, int line, const std::string& message) {
    ++FailureCount();
    std::cerr << file << "(" << line << "): FAIL: " << message << '\n';
}

struct Registrar {
    Registrar(const char* name, void (*run)()) { Registry().push_back(TestCase{name, run}); }
};

template <typename T>
std::string Describe(const T& value) {
    std::ostringstream stream;
    if constexpr (std::is_same_v<std::decay_t<T>, bool>) {
        stream << (value ? "true" : "false");
    } else {
        stream << value;
    }
    return stream.str();
}

inline void Check(bool condition, const char* expression, const char* file, int line) {
    if (!condition) {
        RecordFailure(file, line, std::string("CHECK(") + expression + ")");
    }
}

template <typename A, typename B>
void CheckEqual(const A& actual, const B& expected, const char* actualExpression, const char* expectedExpression,
                const char* file, int line) {
    if (!(actual == expected)) {
        RecordFailure(file, line, std::string("CHECK_EQ(") + actualExpression + ", " + expectedExpression +
                                       "): actual=" + Describe(actual) + ", expected=" + Describe(expected));
    }
}

template <typename A, typename B, typename T>
void CheckNear(const A& actual, const B& expected, const T& tolerance, const char* actualExpression,
               const char* expectedExpression, const char* file, int line) {
    const long double a = static_cast<long double>(actual);
    const long double e = static_cast<long double>(expected);
    const long double t = static_cast<long double>(tolerance);
    if (!(std::fabs(a - e) <= std::fabs(t))) {
        RecordFailure(file, line, std::string("CHECK_NEAR(") + actualExpression + ", " + expectedExpression +
                                       ", " + std::to_string(t) + "): actual=" + Describe(actual) +
                                       ", expected=" + Describe(expected));
    }
}

}  // namespace test
}  // namespace game2d

#define TEST_CASE_IMPL(name, id)                                                               \
    static void TestFunction_##id();                                                          \
    static const ::game2d::test::Registrar TestRegistrar_##id(name, &TestFunction_##id);      \
    static void TestFunction_##id()

#define TEST_CASE_EXPAND(name, id) TEST_CASE_IMPL(name, id)
#define TEST_CASE(name) TEST_CASE_EXPAND(name, __COUNTER__)

#define CHECK(expression) ::game2d::test::Check(!!(expression), #expression, __FILE__, __LINE__)
#define CHECK_FALSE(expression) \
    ::game2d::test::Check(!(expression), "!(" #expression ")", __FILE__, __LINE__)
#define CHECK_EQ(actual, expected) \
    ::game2d::test::CheckEqual((actual), (expected), #actual, #expected, __FILE__, __LINE__)
#define CHECK_NEAR(actual, expected, tolerance) \
    ::game2d::test::CheckNear((actual), (expected), (tolerance), #actual, #expected, __FILE__, __LINE__)

#endif  // GAME2D_TESTS_TEST_SUPPORT_HPP_
