#include "TestSupport.hpp"

#include <exception>
#include <iostream>

int main() {
    const auto& tests = game2d::test::Registry();
    std::cout << "Running " << tests.size() << " test cases\n";
    for (const auto& test : tests) {
        const int failuresBefore = game2d::test::FailureCount();
        std::cout << "[ RUN      ] " << test.name << '\n';
        try {
            test.run();
        } catch (const std::exception& exception) {
            game2d::test::RecordFailure(__FILE__, __LINE__,
                                        std::string("uncaught std::exception: ") + exception.what());
        } catch (...) {
            game2d::test::RecordFailure(__FILE__, __LINE__, "uncaught unknown exception");
        }
        const bool passed = game2d::test::FailureCount() == failuresBefore;
        std::cout << (passed ? "[       OK ] " : "[  FAILED  ] ") << test.name << '\n';
    }

    const int failures = game2d::test::FailureCount();
    std::cout << (failures == 0 ? "PASSED" : "FAILED") << ": " << tests.size() << " test case(s), " << failures
              << " failed check(s)\n";
    return failures == 0 ? 0 : 1;
}
