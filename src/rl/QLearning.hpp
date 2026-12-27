#ifndef RL_QLEARNING_HPP_
#define RL_QLEARNING_HPP_

#include "engine/Rng.hpp"
#include "rl/Matrix.hpp"

#include <vector>

namespace rl {

struct QLearningConfig {
    float alpha = 0.1f;
    float gamma = 0.95f;
    float epsilonStart = 1.0f;
    float epsilonMin = 0.05f;
    float epsilonDecay = 0.99f;
};

// Tabular Q-learning with epsilon-greedy exploration.
class QLearning {
public:
    QLearning(int stateCount, int actionCount, const QLearningConfig& config = QLearningConfig());

    void Reset();

    // Epsilon-greedy action selection; the caller owns the random source so runs stay reproducible.
    int SelectAction(int state, game2d::Rng& rng);
    int GreedyAction(int state) const;

    void Update(int state, int action, float reward, int nextState, bool terminal);
    void DecayEpsilon();

    float QValue(int state, int action) const;
    float MaxQ(int state) const;
    int Visits(int state) const;

    float Epsilon() const { return m_epsilon; }
    int StateCount() const { return m_stateCount; }
    int ActionCount() const { return m_actionCount; }
    const QLearningConfig& Config() const { return m_config; }

private:
    QLearningConfig m_config;
    int m_stateCount = 0;
    int m_actionCount = 0;
    // Q 表：行代表状态，列代表动作，m_q(state, action) 就是 Q(s, a)。
    Matrix<float> m_q;
    // 访问次数按“状态”统计，而不是按 (状态, 动作) 统计，所以保留一维数组。
    std::vector<int> m_visits;
    float m_epsilon = 1.0f;
};

}    // namespace rl

#endif    // RL_QLEARNING_HPP_
