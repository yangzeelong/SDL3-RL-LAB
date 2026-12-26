#ifndef GAME2D_ENGINE_GAME_HPP_
#define GAME2D_ENGINE_GAME_HPP_

#include "engine/AssetStore.hpp"
#include "engine/Camera2D.hpp"
#include "engine/Common.hpp"
#include "engine/Define.hpp"
#include "engine/Error.hpp"
#include "engine/Input.hpp"
#include "engine/audio/Audio.hpp"
#include "engine/render/Renderer2D.hpp"
#include "engine/ui/Hud.hpp"

#include <SDL3/SDL.h>

#include <cstdint>
#include <memory>
#include <string>

namespace game2d {

class Scene;

struct GameOptions {
    bool smokeTest = false;
    std::string screenshotPath;
    double demoSeconds = 0.0;
    int displayIndex = -1;  // -1 keeps default display placement
    uint32_t seed = 0;      // 0 picks a random seed per run
    bool helpRequested = false;
    bool versionRequested = false;
};

// Application shell: owns the window, 2D renderer, engine services, and active scene.
class Game : public NonCopyable {
public:
    static Game& GetInstance();

    ~Game();

    Error Init(const std::string& title, int width, int height, int displayIndex = -1);
    Error DeInit();

    Error SetScene(std::unique_ptr<Scene> scene);
    Error Run(const GameOptions& options);

private:
    Game() = default;

    void HandleEvent();
    void Update(float deltaTime);
    void Render(bool present);

    SDL_Window* m_window = nullptr;

    Renderer2D m_renderer;
    AssetStore m_assets;
    Input m_input;
    Audio m_audio;
    Hud m_hud;
    Camera2D m_camera;

    std::unique_ptr<Scene> m_currentScene;
    bool m_running = false;
    int m_width = kWindowWidth;
    int m_height = kWindowHeight;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_GAME_HPP_
