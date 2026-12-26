#include "engine/render/SpriteAnim.hpp"

#include <algorithm>

namespace game2d {

void SpriteAnim::InitSheet(SDL_Texture* texture, int32_t frameCount, float scale, bool loop, int32_t fps) {
    m_texture = texture;
    m_totalFrames = std::max(1, frameCount);
    m_scale = scale;
    m_loop = loop;
    m_fps = std::max(1, fps);
    m_currentFrame = 0;
    m_frameTimer = 0.0f;
    m_finished = false;

    if (m_texture) {
        float texW = 0.0f;
        float texH = 0.0f;
        SDL_GetTextureSize(m_texture, &texW, &texH);
        const float frameW = texW / static_cast<float>(m_totalFrames);
        m_baseSize = FSize{frameW, texH};
        m_drawSize = FSize{frameW * m_scale, texH * m_scale};
        UpdateSrcRect();
    }
}

void SpriteAnim::Update(float deltaTime) {
    if (m_finished || m_totalFrames <= 1) {
        return;
    }

    m_frameTimer += deltaTime;
    const float frameDuration = 1.0f / static_cast<float>(m_fps);
    while (m_frameTimer >= frameDuration) {
        m_frameTimer -= frameDuration;
        ++m_currentFrame;
        if (m_currentFrame >= m_totalFrames) {
            if (m_loop) {
                m_currentFrame = 0;
            } else {
                m_currentFrame = m_totalFrames - 1;
                m_finished = true;
                break;
            }
        }
    }
    UpdateSrcRect();
}

void SpriteAnim::Reset() {
    m_currentFrame = 0;
    m_frameTimer = 0.0f;
    m_finished = false;
    UpdateSrcRect();
}

void SpriteAnim::UpdateSrcRect() {
    m_srcRect = SDL_FRect{static_cast<float>(m_currentFrame) * m_baseSize.width, 0.0f, m_baseSize.width,
                          m_baseSize.height};
}

}  // namespace game2d
