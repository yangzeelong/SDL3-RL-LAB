#ifndef GAME2D_ENGINE_RENDER_SPRITE_ANIM_HPP_
#define GAME2D_ENGINE_RENDER_SPRITE_ANIM_HPP_

#include "engine/render/Sprite.hpp"

#include <cstdint>

namespace game2d {

// Horizontal sprite-sheet animation driven by frame count and FPS.
class SpriteAnim : public Sprite {
    using Parent = Sprite;

public:
    void InitSheet(SDL_Texture* texture, int32_t frameCount, float scale = 1.0f, bool loop = true, int32_t fps = 10);

    void Update(float deltaTime);
    void Reset();

    bool IsFinished() const { return m_finished; }
    int32_t GetCurrentFrame() const { return m_currentFrame; }

private:
    void UpdateSrcRect();

    bool m_loop = true;
    bool m_finished = false;
    int32_t m_currentFrame = 0;
    int32_t m_totalFrames = 1;
    int32_t m_fps = 10;
    float m_frameTimer = 0.0f;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_RENDER_SPRITE_ANIM_HPP_
