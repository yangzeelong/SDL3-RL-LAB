#ifndef GAME2D_ENGINE_SCENE_SCENE_HPP_
#define GAME2D_ENGINE_SCENE_SCENE_HPP_

#include "engine/AssetStore.hpp"
#include "engine/Camera2D.hpp"
#include "engine/Object.hpp"
#include "engine/audio/Audio.hpp"
#include "engine/render/Renderer2D.hpp"
#include "engine/ui/Hud.hpp"

#include <glm/glm.hpp>

namespace game2d {

class Input;

// Engine services handed to a scene at init time.
struct SceneContext {
    Renderer2D* renderer = nullptr;
    AssetStore* assets = nullptr;
    Input* input = nullptr;
    Audio* audio = nullptr;
    Hud* hud = nullptr;
    Camera2D* camera = nullptr;
};

// Base class for 2D scenes. Owns world size and drives update/render of scene objects.
class Scene : public Object {
    using Parent = Object;

public:
    ~Scene() override = default;

    virtual Error Init(const SceneContext& context);
    Error DeInit() override;

    void HandleEvent(const SDL_Event& event) override;
    void Update(float deltaTime) override;
    void Render() override;

    void SetWorldSize(const glm::vec2& size) { m_worldSize = size; }
    const glm::vec2& GetWorldSize() const { return m_worldSize; }

    // Render-only blend factor between the previous and current simulation step; clamped to [0, 1].
    void SetRenderAlpha(float alpha);
    float GetRenderAlpha() const { return m_renderAlpha; }

protected:
    // Camera step helpers shared by Scene::Update and scenes that keep an explicit update order.
    void BeginCameraStep();
    void UpdateCamera(float deltaTime);

    SceneContext m_context;
    glm::vec2 m_worldSize{kWorldWidth, kWorldHeight};
    float m_renderAlpha = 1.0f;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_SCENE_SCENE_HPP_
