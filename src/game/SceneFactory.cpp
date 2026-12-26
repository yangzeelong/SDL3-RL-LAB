#include "game/SceneFactory.hpp"

#include "game/SceneMain.hpp"

namespace game2d {

std::unique_ptr<Scene> SceneFactory::CreateMainScene(uint32_t seed, bool demoMode, int warmupEpisodes) {
    return std::make_unique<SceneMain>(seed, demoMode, warmupEpisodes);
}

}    // namespace game2d
