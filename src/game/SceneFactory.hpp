#ifndef GAME2D_GAME_SCENEFACTORY_HPP_
#define GAME2D_GAME_SCENEFACTORY_HPP_

#include <cstdint>
#include <memory>

namespace game2d {

class Scene;

class SceneFactory {
public:
    // warmupEpisodes > 0 pre-trains before the first frame (used by --screenshot).
    static std::unique_ptr<Scene> CreateMainScene(uint32_t seed, bool demoMode, int warmupEpisodes);
};

}    // namespace game2d

#endif    // GAME2D_GAME_SCENEFACTORY_HPP_
