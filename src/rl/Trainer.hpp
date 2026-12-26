#ifndef RL_TRAINER_HPP_
#define RL_TRAINER_HPP_

#include "engine/Rng.hpp"
#include "rl/GridWorld.hpp"
#include "rl/QLearning.hpp"

#include <cstdint>
#include <vector>

namespace rl {

struct EpisodeRecord {
    float returnValue = 0.0f;
    int steps = 0;
    bool success = false;
    bool pit = false;
};

struct GreedyResult {
    int steps = 0;
    bool success = false;
    bool pit = false;
};

// Drives the environment/agent loop one step at a time so the renderer can visualize training.
class Trainer {
public:
    explicit Trainer(uint32_t seed, const GridWorldConfig& config = GridWorld::DefaultConfig());

    void Reset(uint32_t seed);

    // Advances exactly one environment step. A finished episode is recorded and the next call
    // resets the environment before acting, so the terminal cell stays visible for one frame.
    void Step();
    void RunEpisodes(int count);

    const GridWorld& Env() const { return m_env; }
    const QLearning& Agent() const { return m_agent; }
    uint32_t Seed() const { return m_seed; }

    int Episodes() const { return m_episodes; }
    int TotalSteps() const { return m_totalSteps; }
    int CurrentSteps() const { return m_currentSteps; }
    float CurrentReturn() const { return m_currentReturn; }
    const std::vector<EpisodeRecord>& History() const { return m_history; }
    float BestReturn() const { return m_bestReturn; }
    int Successes() const { return m_successes; }

    float RollingSuccessRate(int window = 50) const;
    float RollingAverageReturn(int window = 50) const;

    // Learning milestones: the episode index where each milestone was first reached, or -1.
    int FirstGoalEpisode() const { return m_firstGoalEpisode; }
    int HalfSuccessEpisode() const { return m_halfSuccessEpisode; }
    int NinetySuccessEpisode() const { return m_ninetySuccessEpisode; }
    int ConvergedEpisode() const { return m_convergedEpisode; }

    // Runs the greedy policy on a copy of the environment without touching training state.
    GreedyResult EvaluateGreedy() const;

private:
    void RecordEpisode();

    GridWorld m_env;
    QLearning m_agent;
    game2d::Rng m_rng;
    uint32_t m_seed = 0;
    int m_episodes = 0;
    int m_totalSteps = 0;
    int m_currentSteps = 0;
    float m_currentReturn = 0.0f;
    float m_bestReturn = 0.0f;
    int m_successes = 0;
    int m_firstGoalEpisode = -1;
    int m_halfSuccessEpisode = -1;
    int m_ninetySuccessEpisode = -1;
    int m_convergedEpisode = -1;
    std::vector<EpisodeRecord> m_history;
};

}    // namespace rl

#endif    // RL_TRAINER_HPP_
