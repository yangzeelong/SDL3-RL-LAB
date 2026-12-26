#include "engine/Camera2D.hpp"

#include <algorithm>
#include <cmath>

namespace game2d {

Error Camera2D::Init(const glm::vec2& viewportSize, const glm::vec2& worldSize) {
    m_viewportSize = viewportSize;
    m_worldSize = worldSize;
    m_position = (m_worldSize - m_viewportSize) * 0.5f;
    ResetShake();
    ClampToWorld();
    SnapPrevious();
    return SUCCESS;
}

void Camera2D::BeginStep() {
    m_previousPosition = m_position;
    m_previousShakeOffset = m_shakeOffset;
}

void Camera2D::Update(float deltaTime) {
    if (m_shakeTimer > 0.0f) {
        m_shakeTimer = std::max(0.0f, m_shakeTimer - deltaTime);
        m_shakePhase += deltaTime * 55.0f;
        const float ratio = m_shakeDuration > 0.0f ? (m_shakeTimer / m_shakeDuration) : 0.0f;
        const float amplitude = m_shakeIntensity * ratio;
        m_shakeOffset.x = std::sin(m_shakePhase * 1.3f) * amplitude;
        m_shakeOffset.y = std::cos(m_shakePhase * 1.9f) * amplitude;
    } else {
        m_shakeOffset = glm::vec2(0.0f);
    }
}

glm::vec2 Camera2D::GetInterpolatedPosition(float alpha) const {
    const float t = std::clamp(alpha, 0.0f, 1.0f);
    return glm::mix(m_previousPosition + m_previousShakeOffset, m_position + m_shakeOffset, t);
}

void Camera2D::SetPosition(const glm::vec2& topLeft) {
    m_position = topLeft;
    ClampToWorld();
    SnapPrevious();
}

void Camera2D::CenterOn(const glm::vec2& worldPoint) {
    m_position = worldPoint - m_viewportSize * 0.5f;
    ClampToWorld();
    SnapPrevious();
}

void Camera2D::Follow(const glm::vec2& targetWorldPos, float deltaTime, float smoothSpeed) {
    const glm::vec2 desired = targetWorldPos - m_viewportSize * 0.5f;
    const float t = 1.0f - std::exp(-smoothSpeed * deltaTime);
    m_position = m_position + (desired - m_position) * t;
    ClampToWorld();
}

void Camera2D::AddShake(float intensity, float duration) {
    if (intensity >= m_shakeIntensity || m_shakeTimer <= 0.0f) {
        m_shakeIntensity = intensity;
        m_shakeDuration = duration;
        m_shakeTimer = duration;
    }
}

void Camera2D::ResetShake() {
    m_shakeTimer = 0.0f;
    m_shakeDuration = 0.0f;
    m_shakeIntensity = 0.0f;
    m_shakePhase = 0.0f;
    m_shakeOffset = glm::vec2(0.0f);
    m_previousShakeOffset = glm::vec2(0.0f);
}

void Camera2D::SetViewportSize(const glm::vec2& viewportSize) {
    m_viewportSize = viewportSize;
    ClampToWorld();
    SnapPrevious();
}

void Camera2D::SetWorldSize(const glm::vec2& worldSize) {
    m_worldSize = worldSize;
    ClampToWorld();
    SnapPrevious();
}

void Camera2D::ClampToWorld() {
    constexpr float kOverScrollMargin = 48.0f;
    const float maxX = std::max(-kOverScrollMargin, m_worldSize.x - m_viewportSize.x + kOverScrollMargin);
    const float maxY = std::max(-kOverScrollMargin, m_worldSize.y - m_viewportSize.y + kOverScrollMargin);
    m_position.x = std::clamp(m_position.x, -kOverScrollMargin, maxX);
    m_position.y = std::clamp(m_position.y, -kOverScrollMargin, maxY);
}

void Camera2D::SnapPrevious() {
    m_previousPosition = m_position;
    m_previousShakeOffset = m_shakeOffset;
}

}  // namespace game2d
