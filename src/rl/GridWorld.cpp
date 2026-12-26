#include "rl/GridWorld.hpp"

#include <algorithm>

namespace rl {

GridWorldConfig GridWorld::DefaultConfig() {
    GridWorldConfig config;
    // 12x8 hand-authored maze: a long corridor from the bottom-left start to the top-right goal,
    // with three pits that punish greedy shortcuts.
    config.layout = {
        "...........G",
        ".WWW.WWWW...",
        "...W....WxW.",
        "WW.WWW..W.W.",
        ".....W.xW...",
        ".WWW.W.WWW..",
        "..xW........",
        "S..WWWW..W..",
    };
    config.maxSteps = 200;
    return config;
}

GridWorld::GridWorld(const GridWorldConfig& config) : m_config(config) {
    m_rows = static_cast<int>(m_config.layout.size());
    for (const std::string& line : m_config.layout) {
        m_cols = std::max(m_cols, static_cast<int>(line.size()));
    }
    if (m_rows <= 0 || m_cols <= 0) {
        m_rows = 1;
        m_cols = 1;
        m_config.layout = {"S"};
    }

    // A layout without a goal keeps an unreachable sentinel so the start cell is never treated as the goal.
    m_goalCol = -1;
    m_goalRow = -1;

    m_cells.assign(static_cast<size_t>(m_cols) * static_cast<size_t>(m_rows), CellType::Wall);
    for (int row = 0; row < m_rows; ++row) {
        const std::string& line = m_config.layout[static_cast<size_t>(row)];
        for (int col = 0; col < static_cast<int>(line.size()); ++col) {
            const char symbol = line[static_cast<size_t>(col)];
            CellType cell = CellType::Floor;
            switch (symbol) {
                case '#':
                    cell = CellType::Wall;
                    break;
                case 'x':
                    cell = CellType::Pit;
                    break;
                case 'S':
                    m_startCol = col;
                    m_startRow = row;
                    break;
                case 'G':
                    m_goalCol = col;
                    m_goalRow = row;
                    break;
                default:
                    break;
            }
            m_cells[static_cast<size_t>(row) * static_cast<size_t>(m_cols) + static_cast<size_t>(col)] = cell;
        }
    }

    Reset();
}

void GridWorld::Reset() {
    m_col = m_startCol;
    m_row = m_startRow;
    m_steps = 0;
    m_terminal = false;
    m_reachedGoal = false;
    m_fellInPit = false;
}

float GridWorld::Step(Action action) {
    if (m_terminal) {
        return 0.0f;
    }

    const int targetCol = m_col + ActionDeltaCol(action);
    const int targetRow = m_row + ActionDeltaRow(action);

    float reward = m_config.stepReward;
    if (!InBounds(targetCol, targetRow) || IsWall(targetCol, targetRow)) {
        reward = m_config.wallPenalty;
    } else {
        m_col = targetCol;
        m_row = targetRow;
    }

    ++m_steps;

    if (m_col == m_goalCol && m_row == m_goalRow) {
        m_terminal = true;
        m_reachedGoal = true;
        reward = m_config.goalReward;
    } else if (IsPit(m_col, m_row)) {
        m_terminal = true;
        m_fellInPit = true;
        reward = m_config.pitReward;
    } else if (m_steps >= m_config.maxSteps) {
        m_terminal = true;
    }

    return reward;
}

bool GridWorld::InBounds(int col, int row) const {
    return col >= 0 && col < m_cols && row >= 0 && row < m_rows;
}

CellType GridWorld::CellAt(int col, int row) const {
    if (!InBounds(col, row)) {
        return CellType::Wall;
    }
    return m_cells[static_cast<size_t>(row) * static_cast<size_t>(m_cols) + static_cast<size_t>(col)];
}

bool GridWorld::IsWall(int col, int row) const { return CellAt(col, row) == CellType::Wall; }

bool GridWorld::IsPit(int col, int row) const { return CellAt(col, row) == CellType::Pit; }

int GridWorld::ActionDeltaCol(Action action) {
    switch (action) {
        case Action::Right:
            return 1;
        case Action::Left:
            return -1;
        default:
            return 0;
    }
}

int GridWorld::ActionDeltaRow(Action action) {
    switch (action) {
        case Action::Up:
            return -1;
        case Action::Down:
            return 1;
        default:
            return 0;
    }
}

const char* GridWorld::ActionName(Action action) {
    switch (action) {
        case Action::Up:
            return "UP";
        case Action::Right:
            return "RIGHT";
        case Action::Down:
            return "DOWN";
        case Action::Left:
            return "LEFT";
        default:
            return "?";
    }
}

}    // namespace rl
