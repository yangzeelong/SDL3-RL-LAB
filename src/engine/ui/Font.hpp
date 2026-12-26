#ifndef GAME2D_ENGINE_UI_FONT_HPP_
#define GAME2D_ENGINE_UI_FONT_HPP_

#include "engine/Common.hpp"
#include "engine/Define.hpp"
#include "engine/Error.hpp"
#include "engine/render/Renderer2D.hpp"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

namespace game2d {

// Embedded 5x7 bitmap font covering printable ASCII (0x20..0x7E).
// Draws crisp pixel text via Renderer2D with zero external font files required.
class Font : public NonCopyable {
public:
    Error Init();
    void DeInit();

    void DrawText(const Renderer2D& renderer, std::string_view text, const glm::vec2& position, float pixelSize,
                  const Color& color) const;

    float MeasureWidth(std::string_view text, float pixelSize) const;
    float MeasureHeight(float pixelSize) const { return static_cast<float>(kGlyphHeight) * pixelSize; }

private:
    static constexpr int kGlyphWidth = 5;
    static constexpr int kGlyphHeight = 7;
    std::array<std::array<uint8_t, kGlyphWidth>, 95> m_glyphs{};
    // Reused pixel-rect buffer so DrawText issues one batched fill call without per-frame allocation.
    mutable std::vector<SDL_FRect> m_pixelRects;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_UI_FONT_HPP_
