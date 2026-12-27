#include "rl/QLearning.hpp"

#include <algorithm>

namespace rl {

QLearning::QLearning(int stateCount, int actionCount, const QLearningConfig& config)
    : m_config(config),
      m_stateCount(std::max(0, stateCount)),
      m_actionCount(std::max(1, actionCount)),
      // Q 表：行 = 状态，列 = 动作；每个元素表示 Q(s, a)。
      m_q(m_stateCount, m_actionCount, 0.0f),
      // 访问次数按“状态”统计，而不是按 (状态, 动作) 统计，所以保留一维数组。
      m_visits(static_cast<size_t>(m_stateCount), 0),
      m_epsilon(config.epsilonStart) {}

void QLearning::Reset() {
    // 清空 Q 表和访问次数，并把 epsilon 恢复到初始值，相当于重新开始学习。
    m_q.Fill(0.0f);
    std::fill(m_visits.begin(), m_visits.end(), 0);
    m_epsilon = m_config.epsilonStart;
}

int QLearning::SelectAction(int state, game2d::Rng& rng) {
    // epsilon-greedy 策略：
    // - epsilon 表示“进入随机探索分支”的概率；
    // - 随机探索会从所有合法动作中均匀选择，也可能选中当前 Q 值最大的动作；
    // - 否则调用 GreedyAction，利用当前 Q 表选择估计收益最高的动作。
    // epsilon 越大，探索越多；epsilon 越小，越倾向利用已经学到的经验。
    if (rng.Unit() < m_epsilon) {
        return rng.Range(0, m_actionCount - 1);
    }
    return GreedyAction(state);
}

int QLearning::GreedyAction(int state) const {
    // 当前状态对应 Q 表中的一行；在这一行里找 Q 值最大的动作。
    // 平局时保留当前实现的行为：选择动作编号最小的那个，
    // 因为只有在 value > bestValue 时才更新 bestAction。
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
    // 非法状态/动作直接忽略，保持原有对外语义。
    if (state < 0 || state >= m_stateCount || action < 0 || action >= m_actionCount) {
        return;
    }

    // 当前状态下执行该动作的旧 Q 值：Q(s, a)。
    float& q = m_q(state, action);

    // 下一状态的最大预期收益：max Q(s', a')。
    // 终止状态没有“未来”，所以不再累加未来收益，bootstrap 为 0。
    const float nextMaxQ = terminal ? 0.0f : MaxQ(nextState);

    // TD Target：即时奖励 + 折扣后的未来收益。
    const float target = reward + m_config.gamma * nextMaxQ;

    // TD Error：目标值与当前估计值之间的差距。
    const float tdError = target - q;

    // 使用学习率 alpha 更新 Q 值：
    // Q(s, a) = Q(s, a) + alpha * tdError。
    q += m_config.alpha * tdError;

    // 访问次数按状态统计，用于可视化时区分“没走过的格子”。
    ++m_visits[static_cast<size_t>(state)];
}

void QLearning::DecayEpsilon() {
    // 每个 Episode 结束后衰减一次：
    // - epsilonStart 初始为 1.0，前期几乎纯探索；
    // - 每回合乘以 epsilonDecay（默认 0.99），探索概率逐步下降；
    // - 不低于 epsilonMin（默认 0.05），保留少量探索，避免策略完全僵化。
    m_epsilon = std::max(m_config.epsilonMin, m_epsilon * m_config.epsilonDecay);
}

float QLearning::QValue(int state, int action) const {
    // 非法状态/动作返回 0，保持原有对外语义；正常访问直接读 Q 表的 (state, action) 元素。
    if (state < 0 || state >= m_stateCount || action < 0 || action >= m_actionCount) {
        return 0.0f;
    }
    return m_q(state, action);
}

float QLearning::MaxQ(int state) const {
    // 返回当前状态这一行的最大 Q 值，用于计算 TD Target 中的 max Q(s', a')。
    if (state < 0 || state >= m_stateCount) {
        return 0.0f;
    }
    float best = m_q(state, 0);
    for (int action = 1; action < m_actionCount; ++action) {
        best = std::max(best, m_q(state, action));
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
