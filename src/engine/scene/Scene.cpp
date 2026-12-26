#include "engine/scene/Scene.hpp"

#include <algorithm>

namespace game2d {

Error Scene::Init(const SceneContext& context) {
    m_context = context;
    if (m_context.camera) {
        m_context.camera->SetWorldSize(m_worldSize);
    }
    // Children added after this point inherit the renderer through Object::AddChild.
    SetRenderer(m_context.renderer);
    return Parent::Init();
}

Error Scene::DeInit() { return Parent::DeInit(); }

void Scene::HandleEvent(const SDL_Event& event) { Parent::HandleEvent(event); }

void Scene::BeginCameraStep() {
    if (m_context.camera) {
        m_context.camera->BeginStep();
    }
}

void Scene::UpdateCamera(float deltaTime) {
    if (m_context.camera) {
        m_context.camera->Update(deltaTime);
    }
}

void Scene::Update(float deltaTime) {
    BeginCameraStep();
    Parent::Update(deltaTime);
    UpdateCamera(deltaTime);
}

void Scene::Render() { Parent::Render(); }

void Scene::SetRenderAlpha(float alpha) { m_renderAlpha = std::clamp(alpha, 0.0f, 1.0f); }

}  // namespace game2d
