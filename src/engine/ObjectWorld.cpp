#include "engine/ObjectWorld.hpp"

#include <algorithm>

namespace game2d {

ObjectWorld::ObjectWorld() { m_layer = ObjectLayer::WORLD; }

void ObjectWorld::SyncScreenPosition(const Camera2D& camera) {
    m_screenPos = camera.WorldToScreen(m_worldPos);
}

void ObjectWorld::SyncScreenPosition(const Camera2D& camera, float alpha) {
    m_screenPos = camera.WorldToScreen(GetInterpolatedWorldPosition(alpha), alpha);
}

glm::vec2 ObjectWorld::GetInterpolatedWorldPosition(float alpha) const {
    const float t = std::clamp(alpha, 0.0f, 1.0f);
    return glm::mix(m_previousWorldPos, m_worldPos, t);
}

}  // namespace game2d
