#ifndef GAME2D_ENGINE_UI_HUD_HPP_
#define GAME2D_ENGINE_UI_HUD_HPP_

#include "engine/Common.hpp"
#include "engine/Define.hpp"
#include "engine/Error.hpp"
#include "engine/render/Renderer2D.hpp"
#include "engine/ui/Font.hpp"

#include <glm/glm.hpp>

#include <string_view>

namespace game2d {

// Immediate-mode 2D HUD helper for bars, panels, reticles, and pixel text.
class Hud : public NonCopyable {
public:
    Error Init();
    void DeInit();

    void DrawText(const Renderer2D& renderer, std::string_view text, const glm::vec2& pos, float scale,
                  const Color& color) const;
    void DrawCenteredText(const Renderer2D& renderer, std::string_view text, const glm::vec2& centerPos, float scale,
                          const Color& color) const;
    void DrawBar(const Renderer2D& renderer, const glm::vec2& pos, const glm::vec2& size, float ratio,
                 const Color& fillColor, const Color& bgColor = Color{24, 28, 38, 220},
                 const Color& borderColor = Color{180, 195, 220, 255}) const;
    void DrawReticle(const Renderer2D& renderer, const glm::vec2& screenPos, float radius, const Color& color) const;

private:
    Font m_font;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_UI_HUD_HPP_
