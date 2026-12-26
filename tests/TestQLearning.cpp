#include "TestSupport.hpp"
#include "rl/QLearning.hpp"

TEST_CASE("QLearning update follows the tabular rule") {
    rl::QLearning agent(2, 4);
    agent.Update(0, 0, 1.0f, 1, true);
    CHECK_NEAR(agent.QValue(0, 0), 0.1f, 1e-6f);
    CHECK_EQ(agent.Visits(0), 1);

    agent.Update(0, 0, 0.0f, 1, false);
    CHECK_NEAR(agent.QValue(0, 0), 0.09f, 1e-6f);
    CHECK_EQ(agent.Visits(0), 2);
}

TEST_CASE("QLearning terminal updates do not bootstrap") {
    rl::QLearning agent(2, 4);
    agent.Update(1, 0, 10.0f, 1, true);
    CHECK_NEAR(agent.QValue(1, 0), 1.0f, 1e-6f);

    agent.Update(0, 0, 0.0f, 1, true);
    CHECK_NEAR(agent.QValue(0, 0), 0.0f, 1e-6f);

    agent.Update(0, 1, 0.0f, 1, false);
    CHECK_NEAR(agent.QValue(0, 1), 0.095f, 1e-6f);
}

TEST_CASE("QLearning greedy action picks the highest value") {
    rl::QLearning agent(1, 4);
    agent.Update(0, 2, 1.0f, 0, true);
    CHECK_EQ(agent.GreedyAction(0), 2);

    agent.Update(0, 3, 2.0f, 0, true);
    CHECK_EQ(agent.GreedyAction(0), 3);
}

TEST_CASE("QLearning greedy action breaks ties by the lowest index") {
    rl::QLearning agent(1, 4);
    CHECK_EQ(agent.GreedyAction(0), 0);
}

TEST_CASE("QLearning epsilon decays to the configured minimum") {
    rl::QLearningConfig config;
    config.epsilonStart = 1.0f;
    config.epsilonMin = 0.05f;
    config.epsilonDecay = 0.5f;
    rl::QLearning agent(1, 4, config);

    CHECK_NEAR(agent.Epsilon(), 1.0f, 1e-6f);
    agent.DecayEpsilon();
    CHECK_NEAR(agent.Epsilon(), 0.5f, 1e-6f);
    agent.DecayEpsilon();
    CHECK_NEAR(agent.Epsilon(), 0.25f, 1e-6f);
    agent.DecayEpsilon();
    CHECK_NEAR(agent.Epsilon(), 0.125f, 1e-6f);
    agent.DecayEpsilon();
    CHECK_NEAR(agent.Epsilon(), 0.0625f, 1e-6f);
    agent.DecayEpsilon();
    CHECK_NEAR(agent.Epsilon(), 0.05f, 1e-6f);
}

TEST_CASE("QLearning exploration stays inside the action range") {
    rl::QLearningConfig config;
    config.epsilonStart = 1.0f;
    config.epsilonMin = 1.0f;
    rl::QLearning agent(4, 4, config);
    game2d::Rng rng(7);
    for (int i = 0; i < 200; ++i) {
        const int action = agent.SelectAction(0, rng);
        CHECK(action >= 0 && action < 4);
    }
}

TEST_CASE("QLearning reset clears values and epsilon") {
    rl::QLearning agent(2, 4);
    agent.Update(0, 0, 1.0f, 1, true);
    agent.DecayEpsilon();
    agent.Reset();
    CHECK_NEAR(agent.QValue(0, 0), 0.0f, 1e-6f);
    CHECK_EQ(agent.Visits(0), 0);
    CHECK_NEAR(agent.Epsilon(), 1.0f, 1e-6f);
}
