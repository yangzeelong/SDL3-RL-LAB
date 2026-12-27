#include "rl/Trainer.hpp"

#include <algorithm>
#include <limits>

namespace rl {
namespace {

constexpr size_t kMaxHistory = 2000;

}    // namespace

Trainer::Trainer(uint32_t seed, const GridWorldConfig& config)
    : m_env(config), m_agent(m_env.StateCount(), kActionCount), m_rng(seed), m_seed(seed) {
    Reset(seed);
}

void Trainer::Reset(uint32_t seed) {
    m_seed = seed;
    m_rng.SetSeed(seed);
    m_env.Reset();
    m_agent.Reset();
    m_episodes = 0;
    m_totalSteps = 0;
    m_currentSteps = 0;
    m_currentReturn = 0.0f;
    m_bestReturn = -std::numeric_limits<float>::infinity();
    m_successes = 0;
    m_firstGoalEpisode = -1;
    m_halfSuccessEpisode = -1;
    m_ninetySuccessEpisode = -1;
    m_convergedEpisode = -1;
    m_history.clear();
}

void Trainer::Step() {
    // 一次 Step = 一次“状态 -> 动作 -> 奖励 -> 下一状态”的交互；
    // 一个 Episode = 从 Reset 开始，直到到达终点、踩陷阱或超时为止的若干次 Step。
    if (m_env.IsTerminal()) {
        // 上一回合已经结束：先重置环境，开始新回合。
        // 这里不在 RecordEpisode 时立刻 Reset，是为了让渲染层还能看到终止状态的那一帧。
        m_env.Reset();
        m_currentSteps = 0;
        m_currentReturn = 0.0f;
    }

    // 1. 获取当前状态 s。
    const int state = m_env.StateIndex();
    // 2. Agent 根据 epsilon-greedy 策略选择动作 a。
    const int action = m_agent.SelectAction(state, m_rng);
    // 3. Environment 执行动作；4. 同时得到奖励 r、下一状态 s' 和终止标志。
    const float reward = m_env.Step(static_cast<Action>(action));
    // 5. Agent 使用这次经验 (s, a, r, s', done) 更新 Q 表。
    m_agent.Update(state, action, reward, m_env.StateIndex(), m_env.IsTerminal());

    // 6. 更新训练统计；如果 Episode 结束，记录本回合数据并衰减 epsilon。
    m_currentReturn += reward;
    ++m_currentSteps;
    ++m_totalSteps;

    if (m_env.IsTerminal()) {
        RecordEpisode();
    }
}

void Trainer::RunEpisodes(int count) {
    // 跑完 count 个完整 Episode；如果当前 Episode 还没结束，会先把它跑完。
    if (count <= 0) {
        return;
    }
    const int target = m_episodes + count;
    while (m_episodes < target) {
        Step();
    }
}

void Trainer::RecordEpisode() {
    // 一个 Episode 结束时调用：保存本回合的回报、步数和结果，
    // 更新里程碑，并在最后衰减 epsilon（探索率按回合下降）。
    EpisodeRecord record;
    record.returnValue = m_currentReturn;
    record.steps = m_currentSteps;
    record.success = m_env.ReachedGoal();
    record.pit = m_env.FellInPit();
    m_history.push_back(record);
    if (m_history.size() > kMaxHistory) {
        m_history.erase(m_history.begin(), m_history.begin() + static_cast<std::ptrdiff_t>(kMaxHistory / 2));
    }

    ++m_episodes;
    if (record.success) {
        ++m_successes;
        if (m_firstGoalEpisode < 0) {
            m_firstGoalEpisode = m_episodes;
        }
    }
    m_bestReturn = std::max(m_bestReturn, record.returnValue);

    // Rate-based milestones need a full rolling window before they mean anything.
    if (m_episodes >= 50) {
        const float rate = RollingSuccessRate(50);
        if (m_halfSuccessEpisode < 0 && rate >= 0.5f) {
            m_halfSuccessEpisode = m_episodes;
        }
        if (m_ninetySuccessEpisode < 0 && rate >= 0.9f) {
            m_ninetySuccessEpisode = m_episodes;
        }
        if (m_convergedEpisode < 0 && rate >= 0.95f) {
            m_convergedEpisode = m_episodes;
        }
    }

    m_agent.DecayEpsilon();
}

float Trainer::RollingSuccessRate(int window) const {
    if (m_history.empty() || window <= 0) {
        return 0.0f;
    }
    const size_t count = std::min(m_history.size(), static_cast<size_t>(window));
    int successes = 0;
    for (size_t i = m_history.size() - count; i < m_history.size(); ++i) {
        if (m_history[i].success) {
            ++successes;
        }
    }
    return static_cast<float>(successes) / static_cast<float>(count);
}

float Trainer::RollingAverageReturn(int window) const {
    if (m_history.empty() || window <= 0) {
        return 0.0f;
    }
    const size_t count = std::min(m_history.size(), static_cast<size_t>(window));
    float total = 0.0f;
    for (size_t i = m_history.size() - count; i < m_history.size(); ++i) {
        total += m_history[i].returnValue;
    }
    return total / static_cast<float>(count);
}

GreedyResult Trainer::EvaluateGreedy() const {
    // 复制一份环境，用纯贪心策略从起点跑一遍，不修改训练状态。
    // 这是 headless 模式判断“学到的策略是否真的能到终点”的依据。
    GreedyResult result;
    GridWorld env = m_env;
    env.Reset();
    while (!env.IsTerminal()) {
        const int action = m_agent.GreedyAction(env.StateIndex());
        env.Step(static_cast<Action>(action));
    }
    result.steps = env.Steps();
    result.success = env.ReachedGoal();
    result.pit = env.FellInPit();
    return result;
}

}    // namespace rl
