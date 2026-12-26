#include "TestSupport.hpp"
#include "rl/Trainer.hpp"

TEST_CASE("Trainer counts episodes and steps") {
    rl::Trainer trainer(123);
    CHECK_EQ(trainer.Episodes(), 0);
    CHECK_EQ(trainer.TotalSteps(), 0);

    trainer.RunEpisodes(10);
    CHECK_EQ(trainer.Episodes(), 10);
    CHECK_EQ(trainer.History().size(), 10u);
    CHECK(trainer.TotalSteps() > 0);
}

TEST_CASE("Trainer is deterministic for the same seed") {
    rl::Trainer first(42);
    rl::Trainer second(42);
    first.RunEpisodes(60);
    second.RunEpisodes(60);

    CHECK_EQ(first.Episodes(), second.Episodes());
    CHECK_EQ(first.TotalSteps(), second.TotalSteps());
    CHECK_EQ(first.History().size(), second.History().size());
    for (size_t i = 0; i < first.History().size(); ++i) {
        CHECK_EQ(first.History()[i].steps, second.History()[i].steps);
        CHECK_EQ(first.History()[i].success, second.History()[i].success);
        CHECK_NEAR(first.History()[i].returnValue, second.History()[i].returnValue, 1e-6f);
    }
    for (int state = 0; state < first.Agent().StateCount(); ++state) {
        for (int action = 0; action < first.Agent().ActionCount(); ++action) {
            CHECK_NEAR(first.Agent().QValue(state, action), second.Agent().QValue(state, action), 1e-6f);
        }
    }
}

TEST_CASE("Trainer learns the default maze") {
    rl::Trainer trainer(1);
    CHECK_EQ(trainer.FirstGoalEpisode(), -1);
    CHECK_EQ(trainer.ConvergedEpisode(), -1);

    trainer.RunEpisodes(400);

    const rl::GreedyResult greedy = trainer.EvaluateGreedy();
    CHECK(greedy.success);
    CHECK(greedy.steps <= 30);
    CHECK(trainer.RollingSuccessRate(50) > 0.8f);
    CHECK(trainer.FirstGoalEpisode() > 0);
    CHECK(trainer.ConvergedEpisode() > 0);
}

TEST_CASE("Trainer reset clears learning state") {
    rl::Trainer trainer(7);
    trainer.RunEpisodes(20);
    trainer.Reset(7);

    CHECK_EQ(trainer.Episodes(), 0);
    CHECK_EQ(trainer.TotalSteps(), 0);
    CHECK(trainer.History().empty());
    CHECK_NEAR(trainer.Agent().Epsilon(), 1.0f, 1e-6f);
}
