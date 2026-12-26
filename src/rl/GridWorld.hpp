#ifndef RL_GRIDWORLD_HPP_
#define RL_GRIDWORLD_HPP_

#include <string>
#include <vector>

namespace rl {

enum class CellType : unsigned char {
    Floor = 0,
    Wall = 1,
    Pit = 2,
};

enum class Action : int {
    Up = 0,
    Right = 1,
    Down = 2,
    Left = 3,
};

constexpr int kActionCount = 4;

// Layout characters: '.' floor, '#' wall, 'x' pit, 'S' start, 'G' goal.
struct GridWorldConfig {
    std::vector<std::string> layout;
    int maxSteps = 200;
    float stepReward = -0.01f;
    float wallPenalty = -0.05f;
    float goalReward = 1.0f;
    float pitReward = -1.0f;
};

// Deterministic grid-world MDP: discrete states (cells), four actions, terminal goal/pit/timeout.
class GridWorld {
public:
    static GridWorldConfig DefaultConfig();

    explicit GridWorld(const GridWorldConfig& config);

    void Reset();
    // Applies one action and returns the reward. A terminal episode ignores further actions.
    float Step(Action action);

    bool IsTerminal() const { return m_terminal; }
    bool ReachedGoal() const { return m_reachedGoal; }
    bool FellInPit() const { return m_fellInPit; }
    int Steps() const { return m_steps; }
    int MaxSteps() const { return m_config.maxSteps; }

    int Cols() const { return m_cols; }
    int Rows() const { return m_rows; }
    int Col() const { return m_col; }
    int Row() const { return m_row; }
    int StateIndex() const { return m_row * m_cols + m_col; }
    int StateCount() const { return m_cols * m_rows; }

    bool InBounds(int col, int row) const;
    CellType CellAt(int col, int row) const;
    bool IsWall(int col, int row) const;
    bool IsPit(int col, int row) const;

    int StartCol() const { return m_startCol; }
    int StartRow() const { return m_startRow; }
    int GoalCol() const { return m_goalCol; }
    int GoalRow() const { return m_goalRow; }

    const GridWorldConfig& Config() const { return m_config; }

    static int ActionDeltaCol(Action action);
    static int ActionDeltaRow(Action action);
    static const char* ActionName(Action action);

private:
    GridWorldConfig m_config;
    int m_cols = 0;
    int m_rows = 0;
    std::vector<CellType> m_cells;
    int m_startCol = 0;
    int m_startRow = 0;
    int m_goalCol = 0;
    int m_goalRow = 0;
    int m_col = 0;
    int m_row = 0;
    int m_steps = 0;
    bool m_terminal = false;
    bool m_reachedGoal = false;
    bool m_fellInPit = false;
};

}    // namespace rl

#endif    // RL_GRIDWORLD_HPP_
