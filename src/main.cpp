#include "Cli.hpp"
#include "engine/Game.hpp"
#include "engine/scene/Scene.hpp"
#include "game/SceneFactory.hpp"
#include "rl/Trainer.hpp"

#include <cstdio>
#include <random>
#include <string>

namespace {

uint32_t ResolveSeed(uint32_t seed) {
    if (seed != 0) {
        return seed;
    }
    std::random_device device;
    uint32_t value = device();
    if (value == 0) {
        value = 1;
    }
    return value;
}

int RunHeadless(uint32_t seed, int episodes) {
    rl::Trainer trainer(seed);
    trainer.RunEpisodes(episodes);
    const rl::GreedyResult greedy = trainer.EvaluateGreedy();

    std::printf("episodes=%d\n", trainer.Episodes());
    std::printf("success_rate=%.4f\n", trainer.RollingSuccessRate(50));
    std::printf("avg_return=%.4f\n", trainer.RollingAverageReturn(50));
    std::printf("best_return=%.4f\n", trainer.BestReturn());
    std::printf("total_steps=%d\n", trainer.TotalSteps());
    std::printf("final_epsilon=%.4f\n", trainer.Agent().Epsilon());
    std::printf("greedy_steps=%d\n", greedy.steps);
    std::printf("greedy_success=%d\n", greedy.success ? 1 : 0);
    return 0;
}

}    // namespace

int main(int argc, char* argv[]) {
    game2d::AppOptions options;
    std::string error;
    if (!game2d::ParseCommandLine(argc, argv, options, error)) {
        std::fprintf(stderr, "Error: %s\n", error.c_str());
        game2d::PrintUsage(stderr);
        return 1;
    }

    if (options.game.helpRequested) {
        game2d::PrintUsage(stdout);
        return 0;
    }
    if (options.game.versionRequested) {
        game2d::PrintVersion(stdout);
        return 0;
    }

    const uint32_t seed = ResolveSeed(options.game.seed);
    std::printf("Run seed: %u\n", static_cast<unsigned>(seed));

    if (options.headlessEpisodes > 0) {
        return RunHeadless(seed, options.headlessEpisodes);
    }

    game2d::Game& game = game2d::Game::GetInstance();
    if (game.Init("SDL3-RLDemo", game2d::kWindowWidth, game2d::kWindowHeight, options.game.displayIndex) !=
        game2d::SUCCESS) {
        return 1;
    }

    // Screenshot runs pre-train so the captured frame shows a learned policy instead of an empty Q table.
    const int warmupEpisodes = options.game.screenshotPath.empty() ? 0 : 300;
    if (game.SetScene(game2d::SceneFactory::CreateMainScene(seed, options.game.demoSeconds > 0.0, warmupEpisodes)) !=
        game2d::SUCCESS) {
        game.DeInit();
        return 1;
    }

    const game2d::Error runResult = game.Run(options.game);
    game.DeInit();
    return runResult == game2d::SUCCESS ? 0 : 1;
}
