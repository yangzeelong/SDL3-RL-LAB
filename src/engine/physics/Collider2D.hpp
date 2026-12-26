#ifndef GAME2D_ENGINE_PHYSICS_COLLIDER2D_HPP_
#define GAME2D_ENGINE_PHYSICS_COLLIDER2D_HPP_

#include <glm/glm.hpp>

#include <algorithm>

namespace game2d {

enum class ColliderShape {
    CIRCLE = 0,
    RECT = 1,
};

// Lightweight 2D collider supporting circle and axis-aligned rectangle (AABB) overlap checks.
struct Collider2D {
    ColliderShape shape = ColliderShape::CIRCLE;
    glm::vec2 offset{0.0f, 0.0f};
    float radius = 16.0f;
    glm::vec2 halfSize{16.0f, 16.0f};

    static Collider2D MakeCircle(float r, const glm::vec2& off = glm::vec2(0.0f)) {
        Collider2D c;
        c.shape = ColliderShape::CIRCLE;
        c.radius = r;
        c.offset = off;
        return c;
    }

    static Collider2D MakeRect(const glm::vec2& size, const glm::vec2& off = glm::vec2(0.0f)) {
        Collider2D c;
        c.shape = ColliderShape::RECT;
        c.halfSize = size * 0.5f;
        c.offset = off;
        return c;
    }
};

inline bool CheckCircleCircle(const glm::vec2& centerA, float radiusA, const glm::vec2& centerB, float radiusB) {
    const glm::vec2 diff = centerA - centerB;
    const float sumRadius = radiusA + radiusB;
    return (diff.x * diff.x + diff.y * diff.y) <= (sumRadius * sumRadius);
}

inline bool CheckRectRect(const glm::vec2& centerA, const glm::vec2& halfA, const glm::vec2& centerB,
                          const glm::vec2& halfB) {
    return std::abs(centerA.x - centerB.x) <= (halfA.x + halfB.x) &&
           std::abs(centerA.y - centerB.y) <= (halfA.y + halfB.y);
}

inline bool CheckCircleRect(const glm::vec2& circleCenter, float radius, const glm::vec2& rectCenter,
                            const glm::vec2& rectHalf) {
    const glm::vec2 minPt = rectCenter - rectHalf;
    const glm::vec2 maxPt = rectCenter + rectHalf;
    const glm::vec2 closest(std::clamp(circleCenter.x, minPt.x, maxPt.x),
                            std::clamp(circleCenter.y, minPt.y, maxPt.y));
    const glm::vec2 diff = circleCenter - closest;
    return (diff.x * diff.x + diff.y * diff.y) <= (radius * radius);
}

inline bool CheckOverlap(const Collider2D& a, const glm::vec2& posA, const Collider2D& b, const glm::vec2& posB) {
    const glm::vec2 centerA = posA + a.offset;
    const glm::vec2 centerB = posB + b.offset;

    if (a.shape == ColliderShape::CIRCLE && b.shape == ColliderShape::CIRCLE) {
        return CheckCircleCircle(centerA, a.radius, centerB, b.radius);
    }
    if (a.shape == ColliderShape::RECT && b.shape == ColliderShape::RECT) {
        return CheckRectRect(centerA, a.halfSize, centerB, b.halfSize);
    }
    if (a.shape == ColliderShape::CIRCLE) {
        return CheckCircleRect(centerA, a.radius, centerB, b.halfSize);
    }
    return CheckCircleRect(centerB, b.radius, centerA, a.halfSize);
}

inline glm::vec2 ClampToWorld(const glm::vec2& pos, float margin, const glm::vec2& worldSize) {
    return glm::vec2(std::clamp(pos.x, margin, std::max(margin, worldSize.x - margin)),
                     std::clamp(pos.y, margin, std::max(margin, worldSize.y - margin)));
}

}  // namespace game2d

#endif  // GAME2D_ENGINE_PHYSICS_COLLIDER2D_HPP_
