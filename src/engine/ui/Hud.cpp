#include "engine/ui/Hud.hpp"

#include <algorithm>

namespace game2d {

Error Hud::Init() { return m_font.Init(); }

void Hud::DeInit() { m_font.DeInit(); }

void Hud::DrawText(const Renderer2D& renderer, std::string_view text, const glm::vec2& pos, float scale,
                   const Color& color) const {
    m_font.DrawText(renderer, text, pos + glm::vec2(2.0f, 2.0f), scale, Color{10, 12, 18, 190});
    m_font.DrawText(renderer, text, pos, scale, color);
}

void Hud::DrawCenteredText(const Renderer2D& renderer, std::string_view text, const glm::vec2& centerPos, float scale,
                           const Color& color) const {
    const float w = m_font.MeasureWidth(text, scale);
    const float h = m_font.MeasureHeight(scale);
    DrawText(renderer, text, glm::vec2(centerPos.x - w * 0.5f, centerPos.y - h * 0.5f), scale, color);
}

void Hud::DrawBar(const Renderer2D& renderer, const glm::vec2& pos, const glm::vec2& size, float ratio,
                  const Color& fillColor, const Color& bgColor, const Color& borderColor) const {
    const float clamped = std::clamp(ratio, 0.0f, 1.0f);
    renderer.DrawFilledRect(pos, size, bgColor);
    if (clamped > 0.0f) {
        renderer.DrawFilledRect(pos + glm::vec2(2.0f, 2.0f),
                                glm::vec2((size.x - 4.0f) * clamped, std::max(0.0f, size.y - 4.0f)), fillColor);
    }
    renderer.DrawRect(pos, size, borderColor);
}

void Hud::DrawReticle(const Renderer2D& renderer, const glm::vec2& screenPos, float radius, const Color& color) const {
    renderer.DrawCircle(screenPos, radius, color, 20);
    const float inner = radius * 0.45f;
    const float outer = radius + 5.0f;
    renderer.DrawLine(glm::vec2(screenPos.x - outer, screenPos.y), glm::vec2(screenPos.x - inner, screenPos.y), color);
    renderer.DrawLine(glm::vec2(screenPos.x + inner, screenPos.y), glm::vec2(screenPos.x + outer, screenPos.y), color);
    renderer.DrawLine(glm::vec2(screenPos.x, screenPos.y - outer), glm::vec2(screenPos.x, screenPos.y - inner), color);
    renderer.DrawLine(glm::vec2(screenPos.x, screenPos.y + inner), glm::vec2(screenPos.x, screenPos.y + outer), color);
}

}  // namespace game2d
