#ifndef GAME2D_ENGINE_RENDER_SPRITE_HPP_
#define GAME2D_ENGINE_RENDER_SPRITE_HPP_

#include "engine/Define.hpp"
#include "engine/render/Renderer2D.hpp"

#include <SDL3/SDL_render.h>
#include <glm/glm.hpp>

namespace game2d {

// Renders a single texture (or sub-rectangle) centered around a screen position.
class Sprite {
public:
    Sprite() = default;
    virtual ~Sprite() = default;

    void Init(SDL_Texture* texture, float scale = 1.0f);

    virtual void Render(const Renderer2D& renderer, const glm::vec2& centerScreenPos,
                        const Color& tint = Color{255, 255, 255, 255}) const;

    void SetFlipHorizontal(bool flip) { m_flipHorizontal = flip; }
    bool IsFlipHorizontal() const { return m_flipHorizontal; }

    void SetRotation(double degrees) { m_rotation = degrees; }
    double GetRotation() const { return m_rotation; }

    void SetScale(float scale);
    FSize GetDrawSize() const { return m_drawSize; }

protected:
    SDL_Texture* m_texture = nullptr;
    SDL_FRect m_srcRect{0.0f, 0.0f, 0.0f, 0.0f};
    FSize m_baseSize{0.0f, 0.0f};
    FSize m_drawSize{0.0f, 0.0f};
    float m_scale = 1.0f;
    double m_rotation = 0.0;
    bool m_flipHorizontal = false;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_RENDER_SPRITE_HPP_
