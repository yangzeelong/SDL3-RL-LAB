#ifndef RL_MATRIX_HPP_
#define RL_MATRIX_HPP_

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace rl {

// 轻量级二维矩阵：内部仍然用一维 std::vector<T> 连续存储，行优先。
// 只提供本项目需要的接口，不实现矩阵乘法、转置等暂时用不到的功能。
template <typename T>
class Matrix {
public:
    Matrix(int rows, int cols, const T& initialValue = T())
        : m_rows(rows > 0 ? rows : 0),
          m_cols(cols > 0 ? cols : 0),
          m_data(static_cast<size_t>(m_rows) * static_cast<size_t>(m_cols), initialValue) {}

    // 非 const 版本返回元素引用，可以直接赋值，例如 m_q(state, action) = 0.0f。
    T& operator()(int row, int col) { return m_data[Index(row, col)]; }

    // const 版本用于只读访问，例如 QValue() 和 MaxQ()。
    const T& operator()(int row, int col) const { return m_data[Index(row, col)]; }

    int Rows() const { return m_rows; }
    int Cols() const { return m_cols; }

    // 把所有元素重置为同一个值，例如每个 Episode 开始前清空 Q 表。
    void Fill(const T& value) { std::fill(m_data.begin(), m_data.end(), value); }

private:
    // 行优先下标映射：index = row * cols + col。
    // 越界访问属于调用方错误，这里抛出 std::out_of_range，便于测试和定位问题。
    size_t Index(int row, int col) const {
        if (row < 0 || row >= m_rows || col < 0 || col >= m_cols) {
            throw std::out_of_range("Matrix index out of range");
        }
        return static_cast<size_t>(row) * static_cast<size_t>(m_cols) + static_cast<size_t>(col);
    }

    int m_rows = 0;
    int m_cols = 0;
    std::vector<T> m_data;
};

}    // namespace rl

#endif    // RL_MATRIX_HPP_
