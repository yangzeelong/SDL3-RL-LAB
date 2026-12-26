#include "TestSupport.hpp"
#include "rl/GridWorld.hpp"

#include <queue>
#include <utility>
#include <vector>

TEST_CASE("GridWorld default layout") {
    rl::GridWorld env(rl::GridWorld::DefaultConfig());
    CHECK_EQ(env.Cols(), 12);
    CHECK_EQ(env.Rows(), 8);
    CHECK_EQ(env.StartCol(), 0);
    CHECK_EQ(env.StartRow(), 7);
    CHECK_EQ(env.GoalCol(), 11);
    CHECK_EQ(env.GoalRow(), 0);
    CHECK_EQ(env.StateCount(), 96);
    CHECK_EQ(env.StateIndex(), 7 * 12);
    CHECK_EQ(env.Steps(), 0);
    CHECK_FALSE(env.IsTerminal());
}

TEST_CASE("GridWorld blocks out-of-bounds moves with the wall penalty") {
    rl::GridWorld env(rl::GridWorld::DefaultConfig());
    const float reward = env.Step(rl::Action::Left);
    CHECK_NEAR(reward, env.Config().wallPenalty, 1e-6f);
    CHECK_EQ(env.Col(), 0);
    CHECK_EQ(env.Row(), 7);
    CHECK_EQ(env.Steps(), 1);
    CHECK_FALSE(env.IsTerminal());
}

TEST_CASE("GridWorld blocks wall cells with the wall penalty") {
    rl::GridWorldConfig config;
    config.layout = {"S#"};
    rl::GridWorld env(config);
    const float reward = env.Step(rl::Action::Right);
    CHECK_NEAR(reward, config.wallPenalty, 1e-6f);
    CHECK_EQ(env.Col(), 0);
    CHECK_EQ(env.Row(), 0);
    CHECK_FALSE(env.IsTerminal());
}

TEST_CASE("GridWorld goal terminates with the goal reward") {
    rl::GridWorldConfig config;
    config.layout = {"SG"};
    rl::GridWorld env(config);
    const float reward = env.Step(rl::Action::Right);
    CHECK_NEAR(reward, config.goalReward, 1e-6f);
    CHECK(env.IsTerminal());
    CHECK(env.ReachedGoal());
    CHECK_FALSE(env.FellInPit());
    CHECK_EQ(env.Col(), 1);
    CHECK_EQ(env.Steps(), 1);
}

TEST_CASE("GridWorld pit terminates with the pit reward") {
    rl::GridWorldConfig config;
    config.layout = {"Sx"};
    rl::GridWorld env(config);
    const float reward = env.Step(rl::Action::Right);
    CHECK_NEAR(reward, config.pitReward, 1e-6f);
    CHECK(env.IsTerminal());
    CHECK(env.FellInPit());
    CHECK_FALSE(env.ReachedGoal());
}

TEST_CASE("GridWorld timeout terminates at max steps") {
    rl::GridWorldConfig config;
    config.layout = {"S."};
    config.maxSteps = 2;
    rl::GridWorld env(config);
    CHECK_FALSE(env.IsTerminal());
    env.Step(rl::Action::Right);
    CHECK_FALSE(env.IsTerminal());
    env.Step(rl::Action::Left);
    CHECK(env.IsTerminal());
    CHECK_FALSE(env.ReachedGoal());
    CHECK_FALSE(env.FellInPit());
    CHECK_EQ(env.Steps(), 2);
}

TEST_CASE("GridWorld reset restores the start state") {
    rl::GridWorld env(rl::GridWorld::DefaultConfig());
    env.Step(rl::Action::Up);
    env.Step(rl::Action::Up);
    env.Reset();
    CHECK_EQ(env.Col(), env.StartCol());
    CHECK_EQ(env.Row(), env.StartRow());
    CHECK_EQ(env.Steps(), 0);
    CHECK_FALSE(env.IsTerminal());
}

TEST_CASE("GridWorld default maze has a safe path to the goal") {
    rl::GridWorld env(rl::GridWorld::DefaultConfig());
    std::vector<int> visited(static_cast<size_t>(env.StateCount()), 0);
    std::queue<std::pair<int, int>> frontier;
    frontier.push({env.StartCol(), env.StartRow()});
    visited[static_cast<size_t>(env.StateIndex())] = 1;

    bool reached = false;
    while (!frontier.empty()) {
        const std::pair<int, int> cell = frontier.front();
        frontier.pop();
        if (cell.first == env.GoalCol() && cell.second == env.GoalRow()) {
            reached = true;
            break;
        }
        for (int action = 0; action < rl::kActionCount; ++action) {
            const int col = cell.first + rl::GridWorld::ActionDeltaCol(static_cast<rl::Action>(action));
            const int row = cell.second + rl::GridWorld::ActionDeltaRow(static_cast<rl::Action>(action));
            if (!env.InBounds(col, row) || env.IsWall(col, row) || env.IsPit(col, row)) {
                continue;
            }
            const size_t index = static_cast<size_t>(row * env.Cols() + col);
            if (visited[index] != 0) {
                continue;
            }
            visited[index] = 1;
            frontier.push({col, row});
        }
    }
    CHECK(reached);
}

TEST_CASE("GridWorld action deltas match the grid axes") {
    CHECK_EQ(rl::GridWorld::ActionDeltaCol(rl::Action::Up), 0);
    CHECK_EQ(rl::GridWorld::ActionDeltaRow(rl::Action::Up), -1);
    CHECK_EQ(rl::GridWorld::ActionDeltaCol(rl::Action::Right), 1);
    CHECK_EQ(rl::GridWorld::ActionDeltaRow(rl::Action::Right), 0);
    CHECK_EQ(rl::GridWorld::ActionDeltaCol(rl::Action::Down), 0);
    CHECK_EQ(rl::GridWorld::ActionDeltaRow(rl::Action::Down), 1);
    CHECK_EQ(rl::GridWorld::ActionDeltaCol(rl::Action::Left), -1);
    CHECK_EQ(rl::GridWorld::ActionDeltaRow(rl::Action::Left), 0);
}
