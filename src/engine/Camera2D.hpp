#ifndef GAME2D_ENGINE_CAMERA2D_HPP_
#define GAME2D_ENGINE_CAMERA2D_HPP_

#include "engine/Error.hpp"

#include <glm/glm.hpp>

namespace game2d {

// 2D orthographic camera supporting smooth target following, world clamping, and screen shake.
class Camera2D {
public:
    Error Init(const glm::vec2& viewportSize, const glm::vec2& worldSize);

    // Stores the current position and shake offset as the interpolation source for this step.
    void BeginStep();

    void Update(float deltaTime);

    void SetPosition(const glm::vec2& topLeft);
    void CenterOn(const glm::vec2& worldPoint);
    void Follow(const glm::vec2& targetWorldPos, float deltaTime, float smoothSpeed = 10.0f);
    void AddShake(float intensity, float duration);
    void ResetShake();

    void SetViewportSize(const glm::vec2& viewportSize);
    void SetWorldSize(const glm::vec2& worldSize);

    glm::vec2 GetPosition() const { return m_position + m_shakeOffset; }
    // Render-only blend between the previous and current step; alpha is clamped to [0, 1].
    glm::vec2 GetInterpolatedPosition(float alpha) const;
    glm::vec2 GetViewportSize() const { return m_viewportSize; }
    glm::vec2 GetWorldSize() const { return m_worldSize; }

    glm::vec2 WorldToScreen(const glm::vec2& worldPos) const { return worldPos - GetPosition(); }
    glm::vec2 WorldToScreen(const glm::vec2& worldPos, float alpha) const {
        return worldPos - GetInterpolatedPosition(alpha);
    }
    glm::vec2 ScreenToWorld(const glm::vec2& screenPos) const { return screenPos + GetPosition(); }
    glm::vec2 ScreenToWorld(const glm::vec2& screenPos, float alpha) const {
        return screenPos + GetInterpolatedPosition(alpha);
    }

private:
    void ClampToWorld();
    void SnapPrevious();

    glm::vec2 m_position{0.0f, 0.0f};
    glm::vec2 m_previousPosition{0.0f, 0.0f};
    glm::vec2 m_viewportSize{1280.0f, 720.0f};
    glm::vec2 m_worldSize{2400.0f, 1600.0f};

    float m_shakeTimer = 0.0f;
    float m_shakeDuration = 0.0f;
    float m_shakeIntensity = 0.0f;
    float m_shakePhase = 0.0f;
    glm::vec2 m_shakeOffset{0.0f, 0.0f};
    glm::vec2 m_previousShakeOffset{0.0f, 0.0f};
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_CAMERA2D_HPP_
