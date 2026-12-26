#include "engine/render/Sprite.hpp"

namespace game2d {

void Sprite::Init(SDL_Texture* texture, float scale) {
    m_texture = texture;
    m_scale = scale;
    if (m_texture) {
        float w = 0.0f;
        float h = 0.0f;
        SDL_GetTextureSize(m_texture, &w, &h);
        m_baseSize = FSize{w, h};
        m_srcRect = SDL_FRect{0.0f, 0.0f, w, h};
        m_drawSize = FSize{w * m_scale, h * m_scale};
    }
}

void Sprite::SetScale(float scale) {
    m_scale = scale;
    m_drawSize = FSize{m_baseSize.width * m_scale, m_baseSize.height * m_scale};
}

void Sprite::Render(const Renderer2D& renderer, const glm::vec2& centerScreenPos, const Color& tint) const {
    if (!m_texture) {
        return;
    }
    const glm::vec2 topLeft(centerScreenPos.x - m_drawSize.width * 0.5f, centerScreenPos.y - m_drawSize.height * 0.5f);
    renderer.DrawTexture(m_texture, &m_srcRect, topLeft, m_drawSize, m_rotation, m_flipHorizontal, tint);
}

}  // namespace game2d
