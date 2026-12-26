#ifndef GAME2D_ENGINE_OBJECT_HPP_
#define GAME2D_ENGINE_OBJECT_HPP_

#include "engine/Define.hpp"
#include "engine/Error.hpp"

#include <SDL3/SDL_events.h>

#include <memory>
#include <vector>

namespace game2d {

class Renderer2D;

// Base class for scene objects. Owns child objects via unique_ptr and handles deferred removal.
class Object {
public:
    Object() = default;
    virtual ~Object() = default;

    virtual Error Init();
    virtual Error DeInit();

    virtual void HandleEvent(const SDL_Event& event);
    virtual void Update(float deltaTime);
    virtual void Render();

    void AddChild(std::unique_ptr<Object> child);
    void PurgeRemovedChildren();
    void ClearChildren();

    const std::vector<std::unique_ptr<Object>>& GetChildren() const { return m_children; }

    ObjectLayer GetLayer() const { return m_layer; }
    void SetLayer(ObjectLayer layer) { m_layer = layer; }

    void SetActive(bool active) { m_active = active; }
    bool IsActive() const { return m_active; }

    // Disabled objects keep rendering but stop updating, which freezes gameplay while the scene stays visible.
    void SetUpdateEnabled(bool enabled) { m_updateEnabled = enabled; }
    bool IsUpdateEnabled() const { return m_updateEnabled; }

    void SetRenderOrder(int order) { m_renderOrder = order; }
    int GetRenderOrder() const { return m_renderOrder; }

    void SetRenderer(const Renderer2D* renderer);
    const Renderer2D* GetRenderer() const { return m_renderer; }

    void SetNeedRemove(bool needRemove) {
        m_needRemove = needRemove;
        if (needRemove) {
            m_active = false;
        }
    }
    bool NeedRemove() const { return m_needRemove; }

protected:
    bool m_active = true;
    bool m_needRemove = false;
    bool m_updateEnabled = true;
    int m_renderOrder = 0;
    ObjectLayer m_layer = ObjectLayer::NONE;
    const Renderer2D* m_renderer = nullptr;
    std::vector<std::unique_ptr<Object>> m_children;
    std::vector<Object*> m_sortedChildren;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_OBJECT_HPP_
