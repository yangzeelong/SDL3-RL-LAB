#include "engine/render/Fade.hpp"

#include "engine/render/Renderer2D.hpp"

#include <algorithm>
#include <cstdint>

namespace game2d {

void Fade::StartOut(float duration) {
    if (duration <= 0.0f) {
        m_state = State::IDLE;
        m_duration = 0.0f;
        m_elapsed = 0.0f;
        m_alpha = 1.0f;
        return;
    }
    m_state = State::OUT;
    m_duration = duration;
    m_elapsed = 0.0f;
    m_alpha = 0.0f;
}

void Fade::StartIn(float duration) {
    if (duration <= 0.0f) {
        m_state = State::IDLE;
        m_duration = 0.0f;
        m_elapsed = 0.0f;
        m_alpha = 0.0f;
        return;
    }
    m_state = State::IN;
    m_duration = duration;
    m_elapsed = 0.0f;
    m_alpha = 1.0f;
}

void Fade::Update(float deltaTime) {
    if (m_state == State::IDLE) {
        return;
    }

    m_elapsed += deltaTime;
    const float progress = std::clamp(m_elapsed / m_duration, 0.0f, 1.0f);
    if (m_state == State::OUT) {
        m_alpha = progress;
    } else {
        m_alpha = 1.0f - progress;
    }

    if (progress >= 1.0f) {
        m_state = State::IDLE;
    }
}

void Fade::Render(const Renderer2D& renderer, int width, int height) const {
    if (m_alpha <= 0.0f) {
        return;
    }
    const auto alpha = static_cast<uint8_t>(std::clamp(m_alpha, 0.0f, 1.0f) * 255.0f);
    renderer.DrawFilledRect(glm::vec2(0.0f, 0.0f), glm::vec2(static_cast<float>(width), static_cast<float>(height)),
                            Color{0, 0, 0, alpha});
}

}  // namespace game2d
