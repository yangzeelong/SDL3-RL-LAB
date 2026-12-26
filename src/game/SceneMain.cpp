#include "game/SceneMain.hpp"

#include "engine/Define.hpp"
#include "engine/Input.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace game2d {
namespace {

constexpr float kGridX = 40.0f;
constexpr float kGridY = 96.0f;
constexpr float kCellSize = 64.0f;

constexpr float kPanelX = 848.0f;
constexpr float kPanelY = 96.0f;
constexpr float kPanelWidth = 392.0f;
constexpr float kPanelHeight = 512.0f;

constexpr int kSpeedSteps[] = {1, 2, 4, 8, 16, 64};
constexpr int kSpeedCount = static_cast<int>(sizeof(kSpeedSteps) / sizeof(kSpeedSteps[0]));

constexpr size_t kTrailLength = 48;
constexpr float kReplayStepSeconds = 0.12f;
constexpr float kReplayHoldSeconds = 1.0f;
constexpr size_t kCurvePoints = 300;
constexpr int kRollingWindow = 20;

const Color kFloorA{28, 36, 52, 255};
const Color kFloorB{32, 41, 59, 255};
const Color kWall{52, 60, 80, 255};
const Color kWallEdge{96, 110, 140, 255};
const Color kStart{52, 150, 96, 255};
const Color kGoal{214, 178, 64, 255};
const Color kAgent{96, 224, 255, 255};
const Color kText{224, 232, 246, 255};
const Color kDim{132, 152, 184, 255};
const Color kAccent{110, 200, 255, 255};
const Color kGood{96, 220, 140, 255};
const Color kWarn{240, 196, 96, 255};
const Color kBad{236, 96, 96, 255};

Color LerpColor(const Color& from, const Color& to, float t) {
    const float clamped = std::clamp(t, 0.0f, 1.0f);
    auto mix = [clamped](uint8_t a, uint8_t b) {
        return static_cast<uint8_t>(std::lround(static_cast<float>(a) + (static_cast<float>(b) - a) * clamped));
    };
    return Color{mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b), mix(from.a, to.a)};
}

glm::vec2 Rotate(const glm::vec2& vector, float radians) {
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    return glm::vec2(vector.x * cosine - vector.y * sine, vector.x * sine + vector.y * cosine);
}

}    // namespace

SceneMain::SceneMain(uint32_t seed, bool demoMode, int warmupEpisodes)
    : m_trainer(seed),
      m_replayEnv(rl::GridWorld::DefaultConfig()),
      m_seed(seed),
      m_demoMode(demoMode),
      m_warmupEpisodes(warmupEpisodes) {}

Error SceneMain::Init(const SceneContext& context) {
    if (Scene::Init(context) != SUCCESS) {
        return FAILED_TO_INIT;
    }
    SetWorldSize(glm::vec2(static_cast<float>(kWindowWidth), static_cast<float>(kWindowHeight)));
    if (m_context.camera) {
        m_context.camera->SetWorldSize(GetWorldSize());
        m_context.camera->SetPosition(glm::vec2(0.0f, 0.0f));
    }

    if (m_demoMode) {
        m_speedIndex = kSpeedCount - 1;
    }
    if (m_warmupEpisodes > 0) {
        m_trainer.RunEpisodes(m_warmupEpisodes);
    }

    m_replayEnv = m_trainer.Env();
    m_lastCell = glm::ivec2(m_trainer.Env().Col(), m_trainer.Env().Row());
    PushTrail(m_lastCell.x, m_lastCell.y);
    return SUCCESS;
}

void SceneMain::HandleEvent(const SDL_Event& event) { Parent::HandleEvent(event); }

void SceneMain::Update(float deltaTime) {
    m_time += deltaTime;
    HandleHotkeys();

    if (m_mode == Mode::Training) {
        UpdateTraining(deltaTime);
    } else {
        UpdateReplay(deltaTime);
    }

    m_rateTimer += deltaTime;
    if (m_rateTimer >= 1.0f) {
        m_stepsPerSecond = static_cast<int>(static_cast<float>(m_stepsThisSecond) / m_rateTimer);
        m_stepsThisSecond = 0;
        m_rateTimer = 0.0f;
    }

    Parent::Update(deltaTime);
}

void SceneMain::HandleHotkeys() {
    const Input* input = m_context.input;
    if (!input) {
        return;
    }

    if (input->IsKeyTriggered(SDLK_SPACE)) {
        m_paused = !m_paused;
    }
    if (input->IsKeyTriggered(SDLK_N)) {
        m_mode = Mode::Training;
        m_paused = true;
        AdvanceTrainingSteps(1);
    }
    if (input->IsKeyTriggered(SDLK_E)) {
        m_mode = Mode::Training;
        m_paused = true;
        const int target = m_trainer.Episodes() + 1;
        int guard = 0;
        while (m_trainer.Episodes() < target && guard < 10000) {
            AdvanceTrainingSteps(1);
            ++guard;
        }
    }
    if (input->IsKeyTriggered(SDLK_T)) {
        m_mode = Mode::Training;
        m_paused = false;
    }
    if (input->IsKeyTriggered(SDLK_G)) {
        EnterReplay();
    }
    if (input->IsKeyTriggered(SDLK_R)) {
        ResetTraining(m_seed * 1664525u + 1013904223u);
    }
    for (int i = 0; i < kSpeedCount; ++i) {
        if (input->IsKeyTriggered(SDLK_1 + i)) {
            m_speedIndex = i;
        }
    }
    if (input->IsKeyTriggered(SDLK_Q)) {
        m_showHeatmap = !m_showHeatmap;
    }
    if (input->IsKeyTriggered(SDLK_A)) {
        m_showArrows = !m_showArrows;
    }
}

void SceneMain::UpdateTraining(float deltaTime) {
    (void)deltaTime;
    if (m_paused) {
        return;
    }
    AdvanceTrainingSteps(kSpeedSteps[m_speedIndex]);
}

void SceneMain::AdvanceTrainingSteps(int count) {
    for (int i = 0; i < count; ++i) {
        m_trainer.Step();
        if (m_trainer.CurrentSteps() == 1) {
            // A new episode just started: drop the previous path so no line crosses the grid.
            m_trail.clear();
        }
        const rl::GridWorld& env = m_trainer.Env();
        if (env.Col() != m_lastCell.x || env.Row() != m_lastCell.y) {
            m_lastCell = glm::ivec2(env.Col(), env.Row());
            PushTrail(env.Col(), env.Row());
        }
    }
    m_stepsThisSecond += count;
}

void SceneMain::UpdateReplay(float deltaTime) {
    if (m_replayEnv.IsTerminal()) {
        m_replayHoldTimer += deltaTime;
        if (m_replayHoldTimer >= kReplayHoldSeconds) {
            m_replayEnv.Reset();
            m_replayHoldTimer = 0.0f;
            m_replayStepTimer = 0.0f;
            m_trail.clear();
            PushTrail(m_replayEnv.Col(), m_replayEnv.Row());
        }
        return;
    }

    m_replayStepTimer += deltaTime;
    while (m_replayStepTimer >= kReplayStepSeconds && !m_replayEnv.IsTerminal()) {
        m_replayStepTimer -= kReplayStepSeconds;
        const int action = m_trainer.Agent().GreedyAction(m_replayEnv.StateIndex());
        m_replayEnv.Step(static_cast<rl::Action>(action));
        PushTrail(m_replayEnv.Col(), m_replayEnv.Row());
    }
}

void SceneMain::EnterReplay() {
    m_mode = Mode::Replay;
    m_replayEnv = m_trainer.Env();
    m_replayEnv.Reset();
    m_replayStepTimer = 0.0f;
    m_replayHoldTimer = 0.0f;
    m_trail.clear();
    PushTrail(m_replayEnv.Col(), m_replayEnv.Row());
}

void SceneMain::ResetTraining(uint32_t seed) {
    if (seed == 0) {
        seed = 1;
    }
    m_seed = seed;
    m_trainer.Reset(seed);
    m_mode = Mode::Training;
    m_paused = false;
    m_trail.clear();
    m_lastCell = glm::ivec2(m_trainer.Env().Col(), m_trainer.Env().Row());
    PushTrail(m_lastCell.x, m_lastCell.y);
    m_replayEnv = m_trainer.Env();
    m_replayStepTimer = 0.0f;
    m_replayHoldTimer = 0.0f;
    m_stepsThisSecond = 0;
    m_stepsPerSecond = 0;
    m_rateTimer = 0.0f;
}

void SceneMain::PushTrail(int col, int row) {
    if (!m_trail.empty() && m_trail.back().x == col && m_trail.back().y == row) {
        return;
    }
    m_trail.push_back(glm::ivec2(col, row));
    if (m_trail.size() > kTrailLength) {
        m_trail.erase(m_trail.begin());
    }
}

glm::vec2 SceneMain::CellTopLeft(int col, int row) const {
    return glm::vec2(kGridX + static_cast<float>(col) * kCellSize, kGridY + static_cast<float>(row) * kCellSize);
}

glm::vec2 SceneMain::CellCenter(int col, int row) const {
    return CellTopLeft(col, row) + glm::vec2(kCellSize * 0.5f, kCellSize * 0.5f);
}

void SceneMain::Render() {
    if (!m_context.renderer || !m_context.hud) {
        return;
    }
    const Renderer2D& renderer = *m_context.renderer;
    const Hud& hud = *m_context.hud;

    hud.DrawText(renderer, "SDL3 RL LAB", glm::vec2(40.0f, 28.0f), 3.0f, kText);
    hud.DrawText(renderer, "GRIDWORLD + TABULAR Q-LEARNING", glm::vec2(40.0f, 64.0f), 1.5f, kDim);

    RenderGrid();
    if (m_showHeatmap) {
        RenderHeatmap();
    }
    if (m_showArrows) {
        RenderPolicyArrows();
    }
    RenderTrail();
    RenderAgent();
    RenderPanel();
    RenderMilestone();
    RenderHints();
}

void SceneMain::RenderGrid() {
    const Renderer2D& renderer = *m_context.renderer;
    const Hud& hud = *m_context.hud;
    const rl::GridWorld& env = m_trainer.Env();

    for (int row = 0; row < env.Rows(); ++row) {
        for (int col = 0; col < env.Cols(); ++col) {
            const glm::vec2 topLeft = CellTopLeft(col, row);
            const glm::vec2 size(kCellSize, kCellSize);
            const rl::CellType cell = env.CellAt(col, row);

            if (cell == rl::CellType::Wall) {
                renderer.DrawFilledRect(topLeft, size, kWall);
                renderer.DrawRect(topLeft + glm::vec2(8.0f, 8.0f), size - glm::vec2(16.0f, 16.0f), kWallEdge);
                continue;
            }

            renderer.DrawFilledRect(topLeft, size, ((col + row) % 2 == 0) ? kFloorA : kFloorB);

            if (cell == rl::CellType::Pit) {
                const float pulse = 0.5f + 0.5f * std::sin(m_time * 4.0f);
                const glm::vec2 inset = topLeft + glm::vec2(4.0f, 4.0f);
                const glm::vec2 insetSize = size - glm::vec2(8.0f, 8.0f);
                renderer.DrawFilledRect(inset, insetSize, Color{150, 48, 56, static_cast<uint8_t>(150.0f + 70.0f * pulse)});
                renderer.DrawRect(inset, insetSize, kBad);
            }

            if (col == env.StartCol() && row == env.StartRow()) {
                renderer.DrawRect(topLeft + glm::vec2(3.0f, 3.0f), size - glm::vec2(6.0f, 6.0f), kStart);
                hud.DrawText(renderer, "S", topLeft + glm::vec2(6.0f, 5.0f), 1.5f, kStart);
            }
            if (col == env.GoalCol() && row == env.GoalRow()) {
                renderer.DrawFilledRect(topLeft + glm::vec2(6.0f, 6.0f), size - glm::vec2(12.0f, 12.0f),
                                        Color{214, 178, 64, 210});
                hud.DrawCenteredText(renderer, "G", CellCenter(col, row), 2.0f, Color{40, 34, 16, 255});
            }
        }
    }

    const glm::vec2 gridSize(static_cast<float>(env.Cols()) * kCellSize, static_cast<float>(env.Rows()) * kCellSize);
    renderer.DrawGrid(glm::vec2(kGridX, kGridY), glm::vec2(kGridX, kGridY) + gridSize, kCellSize,
                      Color{70, 84, 110, 110});
    renderer.DrawBoundary(glm::vec2(kGridX, kGridY), glm::vec2(kGridX, kGridY) + gridSize, 2,
                          Color{90, 110, 145, 255});
}

void SceneMain::RenderHeatmap() {
    const Renderer2D& renderer = *m_context.renderer;
    const rl::QLearning& agent = m_trainer.Agent();
    const rl::GridWorld& env = m_trainer.Env();

    float minQ = 0.0f;
    float maxQ = 0.0f;
    bool anyVisited = false;
    for (int state = 0; state < agent.StateCount(); ++state) {
        if (agent.Visits(state) <= 0) {
            continue;
        }
        const float q = agent.MaxQ(state);
        if (!anyVisited) {
            minQ = q;
            maxQ = q;
            anyVisited = true;
        } else {
            minQ = std::min(minQ, q);
            maxQ = std::max(maxQ, q);
        }
    }
    if (!anyVisited || maxQ - minQ < 1e-5f) {
        return;
    }

    for (int row = 0; row < env.Rows(); ++row) {
        for (int col = 0; col < env.Cols(); ++col) {
            if (env.IsWall(col, row) || env.IsPit(col, row)) {
                continue;
            }
            if (col == env.StartCol() && row == env.StartRow()) {
                continue;
            }
            if (col == env.GoalCol() && row == env.GoalRow()) {
                continue;
            }
            const int state = row * env.Cols() + col;
            if (agent.Visits(state) <= 0) {
                continue;
            }
            const float t = (agent.MaxQ(state) - minQ) / (maxQ - minQ);
            const Color color = LerpColor(Color{36, 64, 132, 120}, Color{96, 232, 176, 120}, t);
            renderer.DrawFilledRect(CellTopLeft(col, row) + glm::vec2(2.0f, 2.0f),
                                    glm::vec2(kCellSize - 4.0f, kCellSize - 4.0f), color);
        }
    }
}

void SceneMain::RenderPolicyArrows() {
    const Renderer2D& renderer = *m_context.renderer;
    const rl::QLearning& agent = m_trainer.Agent();
    const rl::GridWorld& env = m_trainer.Env();
    const Color arrowColor{235, 245, 255, 190};

    for (int row = 0; row < env.Rows(); ++row) {
        for (int col = 0; col < env.Cols(); ++col) {
            if (env.IsWall(col, row) || env.IsPit(col, row)) {
                continue;
            }
            if (col == env.GoalCol() && row == env.GoalRow()) {
                continue;
            }
            const int state = row * env.Cols() + col;
            if (agent.Visits(state) <= 0) {
                continue;
            }

            const rl::Action action = static_cast<rl::Action>(agent.GreedyAction(state));
            const glm::vec2 direction(static_cast<float>(rl::GridWorld::ActionDeltaCol(action)),
                                      static_cast<float>(rl::GridWorld::ActionDeltaRow(action)));
            const glm::vec2 center = CellCenter(col, row);
            const glm::vec2 start = center - direction * 8.0f;
            const glm::vec2 end = center + direction * 18.0f;
            renderer.DrawLine(start, end, arrowColor);

            const glm::vec2 back = -direction * 8.0f;
            renderer.DrawLine(end, end + Rotate(back, 0.6f), arrowColor);
            renderer.DrawLine(end, end + Rotate(back, -0.6f), arrowColor);
        }
    }
}

void SceneMain::RenderTrail() {
    if (m_trail.size() < 2) {
        return;
    }
    const Renderer2D& renderer = *m_context.renderer;
    for (size_t i = 1; i < m_trail.size(); ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(m_trail.size() - 1);
        const uint8_t alpha = static_cast<uint8_t>(30.0f + 170.0f * t);
        renderer.DrawLine(CellCenter(m_trail[i - 1].x, m_trail[i - 1].y), CellCenter(m_trail[i].x, m_trail[i].y),
                          Color{90, 200, 255, alpha});
    }
}

void SceneMain::RenderAgent() {
    const Renderer2D& renderer = *m_context.renderer;
    int col = 0;
    int row = 0;
    if (m_mode == Mode::Replay) {
        col = m_replayEnv.Col();
        row = m_replayEnv.Row();
    } else {
        col = m_trainer.Env().Col();
        row = m_trainer.Env().Row();
    }

    const glm::vec2 center = CellCenter(col, row);
    renderer.DrawFilledCircle(center, 16.0f, kAgent, 24);
    renderer.DrawCircle(center, 20.0f, Color{210, 245, 255, 170}, 24);
    renderer.DrawFilledCircle(center, 5.0f, Color{20, 40, 60, 255}, 16);
}

void SceneMain::RenderPanel() {
    const Renderer2D& renderer = *m_context.renderer;
    const Hud& hud = *m_context.hud;
    const rl::GridWorld& env = m_trainer.Env();
    const rl::QLearning& agent = m_trainer.Agent();

    renderer.DrawFilledRect(glm::vec2(kPanelX, kPanelY), glm::vec2(kPanelWidth, kPanelHeight),
                            Color{20, 26, 40, 235});
    renderer.DrawRect(glm::vec2(kPanelX, kPanelY), glm::vec2(kPanelWidth, kPanelHeight), Color{70, 88, 120, 255});

    const float x = kPanelX + 16.0f;
    float y = kPanelY + 14.0f;

    const char* status = "EXPLORING";
    Color statusColor = kAccent;
    if (m_mode == Mode::Replay) {
        status = "GREEDY REPLAY";
        statusColor = kAccent;
    } else if (m_paused) {
        status = "PAUSED";
        statusColor = kWarn;
    } else if (m_trainer.Episodes() >= 50 && m_trainer.RollingSuccessRate(50) >= 0.95f) {
        status = "CONVERGED";
        statusColor = kGoal;
    } else if (agent.Epsilon() > 0.5f) {
        status = "EXPLORING";
        statusColor = kAccent;
    } else if (agent.Epsilon() > 0.15f) {
        status = "LEARNING";
        statusColor = kGood;
    } else {
        status = "EXPLOITING";
        statusColor = kWarn;
    }
    hud.DrawText(renderer, status, glm::vec2(x, y), 2.0f, statusColor);
    y += 30.0f;

    char line[128];
    const int currentSteps = (m_mode == Mode::Replay) ? m_replayEnv.Steps() : m_trainer.CurrentSteps();

    std::snprintf(line, sizeof(line), "EPISODE    %d", m_trainer.Episodes());
    hud.DrawText(renderer, line, glm::vec2(x, y), 1.5f, kText);
    y += 20.0f;

    std::snprintf(line, sizeof(line), "STEP       %d / %d", currentSteps, env.MaxSteps());
    hud.DrawText(renderer, line, glm::vec2(x, y), 1.5f, kText);
    y += 20.0f;

    hud.DrawText(renderer, "EPSILON", glm::vec2(x, y), 1.5f, kText);
    hud.DrawBar(renderer, glm::vec2(x + 110.0f, y + 2.0f), glm::vec2(180.0f, 10.0f), agent.Epsilon(), kAccent);
    std::snprintf(line, sizeof(line), "%.3f", agent.Epsilon());
    hud.DrawText(renderer, line, glm::vec2(x + 300.0f, y), 1.5f, kText);
    y += 20.0f;

    const float successRate = m_trainer.RollingSuccessRate(50);
    hud.DrawText(renderer, "SUCCESS", glm::vec2(x, y), 1.5f, kText);
    hud.DrawBar(renderer, glm::vec2(x + 110.0f, y + 2.0f), glm::vec2(180.0f, 10.0f), successRate, kGood);
    std::snprintf(line, sizeof(line), "%.0f%%", successRate * 100.0f);
    hud.DrawText(renderer, line, glm::vec2(x + 300.0f, y), 1.5f, kText);
    y += 20.0f;

    std::snprintf(line, sizeof(line), "AVG RETURN %.3f", m_trainer.RollingAverageReturn(50));
    hud.DrawText(renderer, line, glm::vec2(x, y), 1.5f, kText);
    y += 20.0f;

    const float bestReturn = m_trainer.Episodes() > 0 ? m_trainer.BestReturn() : 0.0f;
    std::snprintf(line, sizeof(line), "BEST       %.3f", bestReturn);
    hud.DrawText(renderer, line, glm::vec2(x, y), 1.5f, kText);
    y += 20.0f;

    std::snprintf(line, sizeof(line), "STEPS/S    %d", m_stepsPerSecond);
    hud.DrawText(renderer, line, glm::vec2(x, y), 1.5f, kText);
    y += 20.0f;

    std::snprintf(line, sizeof(line), "TOTAL      %d", m_trainer.TotalSteps());
    hud.DrawText(renderer, line, glm::vec2(x, y), 1.5f, kText);
    y += 20.0f;

    std::snprintf(line, sizeof(line), "ALPHA %.2f  GAMMA %.2f", agent.Config().alpha, agent.Config().gamma);
    hud.DrawText(renderer, line, glm::vec2(x, y), 1.5f, kDim);
    y += 20.0f;

    std::snprintf(line, sizeof(line), "SPEED x%d", kSpeedSteps[m_speedIndex]);
    hud.DrawText(renderer, line, glm::vec2(x, y), 1.5f, kDim);

    RenderCurve();

    std::snprintf(line, sizeof(line), "HEATMAP %s   ARROWS %s", m_showHeatmap ? "ON" : "OFF",
                  m_showArrows ? "ON" : "OFF");
    hud.DrawText(renderer, line, glm::vec2(x, kPanelY + 452.0f), 1.2f, kDim);

    std::snprintf(line, sizeof(line), "SEED %u", m_trainer.Seed());
    hud.DrawText(renderer, line, glm::vec2(x, kPanelY + 474.0f), 1.2f, kDim);
}

void SceneMain::RenderCurve() {
    const Renderer2D& renderer = *m_context.renderer;
    const Hud& hud = *m_context.hud;

    const float chartX = kPanelX + 16.0f;
    const float chartWidth = kPanelWidth - 32.0f;
    const float chart1Y = kPanelY + 260.0f;
    const float chart2Y = kPanelY + 364.0f;
    const float chartHeight = 78.0f;

    const std::vector<rl::EpisodeRecord>& history = m_trainer.History();
    const size_t count = std::min(history.size(), kCurvePoints);
    if (count < 2) {
        hud.DrawText(renderer, "WAITING FOR EPISODES...", glm::vec2(chartX, chart1Y + 30.0f), 1.2f, kDim);
        return;
    }
    const size_t start = history.size() - count;

    float minReturn = history[start].returnValue;
    float maxReturn = minReturn;
    for (size_t i = start; i < history.size(); ++i) {
        minReturn = std::min(minReturn, history[i].returnValue);
        maxReturn = std::max(maxReturn, history[i].returnValue);
    }
    if (maxReturn - minReturn < 0.05f) {
        minReturn -= 0.5f;
        maxReturn += 0.5f;
    }

    renderer.DrawFilledRect(glm::vec2(chartX, chart1Y), glm::vec2(chartWidth, chartHeight), Color{14, 18, 28, 255});
    renderer.DrawRect(glm::vec2(chartX, chart1Y), glm::vec2(chartWidth, chartHeight), Color{52, 64, 88, 255});
    auto mapReturn = [&](float value) {
        return chart1Y + chartHeight - (value - minReturn) / (maxReturn - minReturn) * chartHeight;
    };
    if (minReturn < 0.0f && maxReturn > 0.0f) {
        renderer.DrawLine(glm::vec2(chartX, mapReturn(0.0f)), glm::vec2(chartX + chartWidth, mapReturn(0.0f)),
                          Color{60, 72, 96, 255});
    }
    for (size_t i = 1; i < count; ++i) {
        const float x0 = chartX + static_cast<float>(i - 1) * chartWidth / static_cast<float>(count - 1);
        const float x1 = chartX + static_cast<float>(i) * chartWidth / static_cast<float>(count - 1);
        renderer.DrawLine(glm::vec2(x0, mapReturn(history[start + i - 1].returnValue)),
                          glm::vec2(x1, mapReturn(history[start + i].returnValue)), kWarn);
    }
    hud.DrawText(renderer, "RETURN", glm::vec2(chartX, chart1Y - 14.0f), 1.2f, kDim);

    renderer.DrawFilledRect(glm::vec2(chartX, chart2Y), glm::vec2(chartWidth, chartHeight), Color{14, 18, 28, 255});
    renderer.DrawRect(glm::vec2(chartX, chart2Y), glm::vec2(chartWidth, chartHeight), Color{52, 64, 88, 255});
    renderer.DrawLine(glm::vec2(chartX, chart2Y + chartHeight * 0.5f),
                      glm::vec2(chartX + chartWidth, chart2Y + chartHeight * 0.5f), Color{60, 72, 96, 255});

    auto successAt = [&](size_t index) {
        const size_t windowStart =
            index >= static_cast<size_t>(kRollingWindow - 1) ? index - static_cast<size_t>(kRollingWindow - 1) : 0;
        int successes = 0;
        for (size_t i = windowStart; i <= index; ++i) {
            if (history[i].success) {
                ++successes;
            }
        }
        return static_cast<float>(successes) / static_cast<float>(index - windowStart + 1);
    };
    for (size_t i = 1; i < count; ++i) {
        const float x0 = chartX + static_cast<float>(i - 1) * chartWidth / static_cast<float>(count - 1);
        const float x1 = chartX + static_cast<float>(i) * chartWidth / static_cast<float>(count - 1);
        const float y0 = chart2Y + chartHeight - successAt(start + i - 1) * chartHeight;
        const float y1 = chart2Y + chartHeight - successAt(start + i) * chartHeight;
        renderer.DrawLine(glm::vec2(x0, y0), glm::vec2(x1, y1), kGood);
    }
    hud.DrawText(renderer, "SUCCESS RATE (ROLLING 20)", glm::vec2(chartX, chart2Y - 14.0f), 1.2f, kDim);
}

void SceneMain::RenderMilestone() {
    const Renderer2D& renderer = *m_context.renderer;
    const Hud& hud = *m_context.hud;

    char text[96];
    if (m_trainer.ConvergedEpisode() > 0) {
        std::snprintf(text, sizeof(text), "MILESTONE  CONVERGED @ EP %d", m_trainer.ConvergedEpisode());
    } else if (m_trainer.NinetySuccessEpisode() > 0) {
        std::snprintf(text, sizeof(text), "MILESTONE  SUCCESS 90%% @ EP %d", m_trainer.NinetySuccessEpisode());
    } else if (m_trainer.HalfSuccessEpisode() > 0) {
        std::snprintf(text, sizeof(text), "MILESTONE  SUCCESS 50%% @ EP %d", m_trainer.HalfSuccessEpisode());
    } else if (m_trainer.FirstGoalEpisode() > 0) {
        std::snprintf(text, sizeof(text), "MILESTONE  FIRST GOAL @ EP %d", m_trainer.FirstGoalEpisode());
    } else {
        std::snprintf(text, sizeof(text), "MILESTONE  WAITING FOR THE FIRST GOAL");
    }
    hud.DrawText(renderer, text, glm::vec2(40.0f, 620.0f), 1.5f, kAccent);
}

void SceneMain::RenderHints() {
    const Renderer2D& renderer = *m_context.renderer;
    const Hud& hud = *m_context.hud;

    hud.DrawText(renderer,
                 "SPACE PAUSE  N STEP  E EPISODE  T TRAIN  G REPLAY  R RESET  1-6 SPEED  Q HEAT  A ARROWS  ESC QUIT",
                 glm::vec2(40.0f, 664.0f), 1.5f, kDim);

    char seedLine[64];
    std::snprintf(seedLine, sizeof(seedLine), "SEED %u", m_trainer.Seed());
    hud.DrawText(renderer, seedLine, glm::vec2(1120.0f, 664.0f), 1.5f, kDim);
}

}    // namespace game2d
