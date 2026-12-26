#ifndef GAME2D_ENGINE_OBJECT_WORLD_HPP_
#define GAME2D_ENGINE_OBJECT_WORLD_HPP_

#include "engine/Camera2D.hpp"
#include "engine/ObjectScreen.hpp"
#include "engine/physics/Collider2D.hpp"

namespace game2d {

// Object positioned in 2D world coordinates with an optional collider.
class ObjectWorld : public ObjectScreen {
    using Parent = ObjectScreen;

public:
    ObjectWorld();
    ~ObjectWorld() override = default;

    void SyncScreenPosition(const Camera2D& camera);
    // Render-only variant: uses the interpolated world position and interpolated camera position.
    void SyncScreenPosition(const Camera2D& camera, float alpha);

    // Stores the current world position as the interpolation source for this step.
    void BeginStep() { m_previousWorldPos = m_worldPos; }

    // Teleports and resets snap the interpolation source so no stale motion is rendered.
    void SetWorldPosition(const glm::vec2& worldPos) {
        m_worldPos = worldPos;
        m_previousWorldPos = worldPos;
    }
    glm::vec2 GetWorldPosition() const override { return m_worldPos; }
    // Render-only blend between the previous and current step; alpha is clamped to [0, 1].
    glm::vec2 GetInterpolatedWorldPosition(float alpha) const;

    void SetCollider(const Collider2D& collider) { m_collider = collider; }
    const Collider2D& GetCollider() const { return m_collider; }

protected:
    glm::vec2 m_worldPos{0.0f, 0.0f};
    glm::vec2 m_previousWorldPos{0.0f, 0.0f};
    Collider2D m_collider;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_OBJECT_WORLD_HPP_
