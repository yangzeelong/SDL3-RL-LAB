#include "engine/Game.hpp"

#include "engine/FixedTimestep.hpp"
#include "engine/scene/Scene.hpp"

#include <SDL3/SDL_log.h>

namespace game2d {

Game& Game::GetInstance() {
    static Game instance;
    return instance;
}

Game::~Game() = default;

Error Game::Init(const std::string& title, int width, int height, int displayIndex) {
    m_width = width;
    m_height = height;

    auto fail = [this]() {
        m_hud.DeInit();
        m_audio.DeInit();
        m_input.DeInit();
        m_assets.DeInit();
        m_renderer.DeInit();
        if (m_window) {
            SDL_DestroyWindow(m_window);
            m_window = nullptr;
        }
        SDL_Quit();
        return FAILED_TO_INIT;
    };

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init(SDL_INIT_VIDEO) failed: %s", SDL_GetError());
        SDL_Quit();
        return FAILED_TO_INIT;
    }
    // Audio is optional: Audio::Init degrades to silence when the subsystem is unavailable.
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("SDL_InitSubSystem(SDL_INIT_AUDIO) failed, continuing without audio: %s", SDL_GetError());
    }

    m_window = SDL_CreateWindow(title.c_str(), width, height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN);
    if (!m_window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return fail();
    }

    if (displayIndex >= 0) {
        int displayCount = 0;
        SDL_DisplayID* displays = SDL_GetDisplays(&displayCount);
        if (!displays) {
            SDL_Log("SDL_GetDisplays failed: %s", SDL_GetError());
        } else {
            if (displayIndex < displayCount) {
                SDL_Rect bounds;
                if (SDL_GetDisplayBounds(displays[displayIndex], &bounds)) {
                    SDL_Log("Display %d bounds: (%d, %d, %d, %d)", displayIndex, bounds.x, bounds.y, bounds.w,
                            bounds.h);
                    if (!SDL_SetWindowPosition(m_window, bounds.x + (bounds.w - width) / 2,
                                               bounds.y + (bounds.h - height) / 2)) {
                        SDL_Log("SDL_SetWindowPosition failed: %s", SDL_GetError());
                    }
                    int windowX = 0;
                    int windowY = 0;
                    SDL_GetWindowPosition(m_window, &windowX, &windowY);
                    SDL_Log("Window placed on display %d at (%d, %d)", displayIndex, windowX, windowY);
                } else {
                    SDL_Log("SDL_GetDisplayBounds failed: %s", SDL_GetError());
                }
            } else {
                SDL_Log("Display index %d is out of range, %d display(s) available", displayIndex, displayCount);
            }
            SDL_free(displays);
        }
    }

    SDL_ShowWindow(m_window);

    if (m_renderer.Init(m_window, width, height) != SUCCESS) {
        return fail();
    }
    if (m_assets.Init(m_renderer.GetSDLRenderer()) != SUCCESS) {
        return fail();
    }
    if (m_input.Init() != SUCCESS) {
        return fail();
    }
    if (m_audio.Init() != SUCCESS) {
        return fail();
    }
    if (m_hud.Init() != SUCCESS) {
        return fail();
    }
    if (m_camera.Init(glm::vec2(static_cast<float>(width), static_cast<float>(height)),
                      glm::vec2(kWorldWidth, kWorldHeight)) != SUCCESS) {
        return fail();
    }

    m_running = true;
    return SUCCESS;
}

Error Game::DeInit() {
    if (m_currentScene) {
        m_currentScene->DeInit();
        m_currentScene.reset();
    }
    m_hud.DeInit();
    m_audio.DeInit();
    m_input.DeInit();
    m_assets.DeInit();
    m_renderer.DeInit();

    if (m_window) {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    SDL_Quit();
    return SUCCESS;
}

Error Game::SetScene(std::unique_ptr<Scene> scene) {
    if (m_currentScene) {
        m_currentScene->DeInit();
    }
    m_currentScene = std::move(scene);
    if (!m_currentScene) {
        return FAILED_TO_INIT;
    }

    SceneContext context;
    context.renderer = &m_renderer;
    context.assets = &m_assets;
    context.input = &m_input;
    context.audio = &m_audio;
    context.hud = &m_hud;
    context.camera = &m_camera;
    return m_currentScene->Init(context);
}

Error Game::Run(const GameOptions& options) {
    if (options.demoSeconds > 0.0) {
        m_input.SetDemoMode(true);
    }

    // Fixed simulation step ensures deterministic runs for identical input and seed.
    constexpr double kFixedStepSeconds = 1.0 / 120.0;
    constexpr int kMaxStepsPerFrame = 8;
    FixedTimestep fixedTimestep(kFixedStepSeconds, kMaxStepsPerFrame);

    Uint64 lastCounter = SDL_GetPerformanceCounter();
    const Uint64 counterFrequency = SDL_GetPerformanceFrequency();
    int64_t completedSteps = 0;
    int frameCount = 0;
    Error result = SUCCESS;

    while (m_running) {
        HandleEvent();

        const Uint64 nowCounter = SDL_GetPerformanceCounter();
        const double frameSeconds =
            static_cast<double>(nowCounter - lastCounter) / static_cast<double>(counterFrequency);
        lastCounter = nowCounter;

        const int steps = fixedTimestep.Advance(frameSeconds);
        for (int i = 0; i < steps && m_running; ++i) {
            const double stepSeconds = fixedTimestep.GetStepSeconds();
            Update(static_cast<float>(stepSeconds));
            ++completedSteps;
            if (options.demoSeconds > 0.0 &&
                static_cast<long double>(completedSteps) * static_cast<long double>(stepSeconds) >=
                    static_cast<long double>(options.demoSeconds)) {
                m_running = false;
            }
        }

        const bool takeScreenshot = !options.screenshotPath.empty();
        // Interpolation only affects rendering; the simulation stays on the fixed step.
        if (m_currentScene) {
            m_currentScene->SetRenderAlpha(static_cast<float>(fixedTimestep.GetAlpha()));
        }
        Render(!takeScreenshot);

        if (takeScreenshot) {
            result = m_renderer.SaveScreenshot(options.screenshotPath);
            m_renderer.EndFrame();
            m_running = false;
        }

        if (options.smokeTest && ++frameCount >= 60) {
            m_running = false;
        }
    }

    return result;
}

void Game::HandleEvent() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // Convert window mouse coordinates into logical presentation coordinates.
        SDL_ConvertEventToRenderCoordinates(m_renderer.GetSDLRenderer(), &event);

        if (event.type == SDL_EVENT_QUIT) {
            m_running = false;
        } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
            m_running = false;
        }

        m_input.HandleEvent(event);
        if (m_currentScene) {
            m_currentScene->HandleEvent(event);
        }
    }
}

void Game::Update(float deltaTime) {
    if (m_currentScene) {
        m_currentScene->Update(deltaTime);
    }
    m_input.Update(deltaTime);
}

void Game::Render(bool present) {
    m_renderer.BeginFrame(Color{16, 20, 30, 255});
    if (m_currentScene) {
        m_currentScene->Render();
    }
    if (present) {
        m_renderer.EndFrame();
    }
}

}  // namespace game2d
