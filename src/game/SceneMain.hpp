#ifndef GAME2D_GAME_SCENEMAIN_HPP_
#define GAME2D_GAME_SCENEMAIN_HPP_

#include "engine/scene/Scene.hpp"
#include "rl/Trainer.hpp"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace game2d {

// Visualizes tabular Q-learning on a grid-world maze: live training, Q-value heatmap,
// greedy policy arrows, and a greedy replay mode.
class SceneMain : public Scene {
    using Parent = Scene;

public:
    SceneMain(uint32_t seed, bool demoMode, int warmupEpisodes);
    ~SceneMain() override = default;

    Error Init(const SceneContext& context) override;
    void HandleEvent(const SDL_Event& event) override;
    void Update(float deltaTime) override;
    void Render() override;

private:
    enum class Mode {
        Training,
        Replay,
    };

    void HandleHotkeys();
    void UpdateTraining(float deltaTime);
    void UpdateReplay(float deltaTime);
    void AdvanceTrainingSteps(int count);
    void EnterReplay();
    void ResetTraining(uint32_t seed);
    void PushTrail(int col, int row);

    void RenderGrid();
    void RenderHeatmap();
    void RenderPolicyArrows();
    void RenderTrail();
    void RenderAgent();
    void RenderPanel();
    void RenderCurve();
    void RenderMilestone();
    void RenderHints();

    glm::vec2 CellTopLeft(int col, int row) const;
    glm::vec2 CellCenter(int col, int row) const;

    rl::Trainer m_trainer;
    rl::GridWorld m_replayEnv;
    uint32_t m_seed = 0;
    bool m_demoMode = false;
    int m_warmupEpisodes = 0;

    Mode m_mode = Mode::Training;
    bool m_paused = false;
    int m_speedIndex = 1;
    bool m_showHeatmap = true;
    bool m_showArrows = true;

    float m_time = 0.0f;
    float m_replayStepTimer = 0.0f;
    float m_replayHoldTimer = 0.0f;

    std::vector<glm::ivec2> m_trail;
    glm::ivec2 m_lastCell{0, 0};

    float m_rateTimer = 0.0f;
    int m_stepsThisSecond = 0;
    int m_stepsPerSecond = 0;
};

}    // namespace game2d

#endif    // GAME2D_GAME_SCENEMAIN_HPP_
