#include "TestSupport.hpp"
#include "rl/Matrix.hpp"

#include <stdexcept>

TEST_CASE("Matrix stores values with two-dimensional access") {
    rl::Matrix<float> matrix(2, 3, 0.0f);
    CHECK_EQ(matrix.Rows(), 2);
    CHECK_EQ(matrix.Cols(), 3);

    matrix(0, 0) = 1.0f;
    matrix(0, 1) = 2.0f;
    matrix(0, 2) = 3.0f;
    matrix(1, 0) = 4.0f;
    matrix(1, 1) = 5.0f;
    matrix(1, 2) = 6.0f;

    CHECK_NEAR(matrix(0, 0), 1.0f, 1e-6f);
    CHECK_NEAR(matrix(0, 2), 3.0f, 1e-6f);
    CHECK_NEAR(matrix(1, 0), 4.0f, 1e-6f);
    CHECK_NEAR(matrix(1, 2), 6.0f, 1e-6f);
}

TEST_CASE("Matrix maps row-major indices to one-dimensional storage") {
    // 行优先：index = row * cols + col。
    // 这里通过二维访问验证每个位置互不重叠，等价于验证一维下标映射。
    rl::Matrix<int> matrix(3, 4, 0);
    int value = 1;
    for (int row = 0; row < matrix.Rows(); ++row) {
        for (int col = 0; col < matrix.Cols(); ++col) {
            matrix(row, col) = value++;
        }
    }

    value = 1;
    for (int row = 0; row < matrix.Rows(); ++row) {
        for (int col = 0; col < matrix.Cols(); ++col) {
            CHECK_EQ(matrix(row, col), value++);
        }
    }
}

TEST_CASE("Matrix initializes every element") {
    rl::Matrix<int> matrix(3, 4, 7);
    for (int row = 0; row < matrix.Rows(); ++row) {
        for (int col = 0; col < matrix.Cols(); ++col) {
            CHECK_EQ(matrix(row, col), 7);
        }
    }
}

TEST_CASE("Matrix Fill overwrites every element") {
    rl::Matrix<float> matrix(2, 2, 1.0f);
    matrix.Fill(3.5f);
    for (int row = 0; row < matrix.Rows(); ++row) {
        for (int col = 0; col < matrix.Cols(); ++col) {
            CHECK_NEAR(matrix(row, col), 3.5f, 1e-6f);
        }
    }
}

TEST_CASE("Matrix rejects out-of-range access") {
    rl::Matrix<int> matrix(2, 3, 0);

    bool threw = false;
    try {
        matrix(2, 0) = 1;
    } catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        matrix(0, 3) = 1;
    } catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        (void)matrix(-1, 0);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);

    const rl::Matrix<int>& constMatrix = matrix;
    threw = false;
    try {
        (void)constMatrix(0, 3);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);
}

TEST_CASE("Matrix handles empty dimensions") {
    rl::Matrix<int> matrix(0, 5, 0);
    CHECK_EQ(matrix.Rows(), 0);
    CHECK_EQ(matrix.Cols(), 5);
    matrix.Fill(1);

    bool threw = false;
    try {
        (void)matrix(0, 0);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);

    rl::Matrix<int> negative(-1, -2, 0);
    CHECK_EQ(negative.Rows(), 0);
    CHECK_EQ(negative.Cols(), 0);
}
