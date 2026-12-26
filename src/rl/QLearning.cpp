#include "rl/QLearning.hpp"

#include <algorithm>

namespace rl {

QLearning::QLearning(int stateCount, int actionCount, const QLearningConfig& config)
    : m_config(config),
      m_stateCount(std::max(0, stateCount)),
      m_actionCount(std::max(1, actionCount)),
      m_q(static_cast<size_t>(std::max(0, stateCount)) * static_cast<size_t>(std::max(1, actionCount)), 0.0f),
      m_visits(static_cast<size_t>(std::max(0, stateCount)), 0),
      m_epsilon(config.epsilonStart) {}

void QLearning::Reset() {
    std::fill(m_q.begin(), m_q.end(), 0.0f);
    std::fill(m_visits.begin(), m_visits.end(), 0);
    m_epsilon = m_config.epsilonStart;
}

int QLearning::SelectAction(int state, game2d::Rng& rng) {
    if (rng.Unit() < m_epsilon) {
        return rng.Range(0, m_actionCount - 1);
    }
    return GreedyAction(state);
}

int QLearning::GreedyAction(int state) const {
    int bestAction = 0;
    float bestValue = QValue(state, 0);
    for (int action = 1; action < m_actionCount; ++action) {
        const float value = QValue(state, action);
        if (value > bestValue) {
            bestValue = value;
            bestAction = action;
        }
    }
    return bestAction;
}

void QLearning::Update(int state, int action, float reward, int nextState, bool terminal) {
    if (state < 0 || state >= m_stateCount || action < 0 || action >= m_actionCount) {
        return;
    }
    const float bootstrap = terminal ? 0.0f : m_config.gamma * MaxQ(nextState);
    const float target = reward + bootstrap;
    float& q = m_q[static_cast<size_t>(state) * static_cast<size_t>(m_actionCount) + static_cast<size_t>(action)];
    q += m_config.alpha * (target - q);
    ++m_visits[static_cast<size_t>(state)];
}

void QLearning::DecayEpsilon() { m_epsilon = std::max(m_config.epsilonMin, m_epsilon * m_config.epsilonDecay); }

float QLearning::QValue(int state, int action) const {
    if (state < 0 || state >= m_stateCount || action < 0 || action >= m_actionCount) {
        return 0.0f;
    }
    return m_q[static_cast<size_t>(state) * static_cast<size_t>(m_actionCount) + static_cast<size_t>(action)];
}

float QLearning::MaxQ(int state) const {
    if (state < 0 || state >= m_stateCount) {
        return 0.0f;
    }
    float best = QValue(state, 0);
    for (int action = 1; action < m_actionCount; ++action) {
        best = std::max(best, QValue(state, action));
    }
    return best;
}

int QLearning::Visits(int state) const {
    if (state < 0 || state >= m_stateCount) {
        return 0;
    }
    return m_visits[static_cast<size_t>(state)];
}

}    // namespace rl
