#ifndef GAME2D_ENGINE_RENDER_FADE_HPP_
#define GAME2D_ENGINE_RENDER_FADE_HPP_

namespace game2d {

class Renderer2D;

// Full-screen black fade used for scene transitions. OUT fades to black, IN fades back to clear.
class Fade {
public:
    enum class State { IDLE, OUT, IN };

    // Fades from clear to black over duration seconds; a non-positive duration jumps straight to black.
    // In that jump case IsActive() is false, but IsOpaque()/GetAlpha() still report the final state.
    void StartOut(float duration);
    // Fades from black to clear over duration seconds; a non-positive duration jumps straight to clear.
    void StartIn(float duration);

    void Update(float deltaTime);
    void Render(const Renderer2D& renderer, int width, int height) const;

    bool IsActive() const { return m_state != State::IDLE; }
    bool IsOpaque() const { return m_alpha >= 1.0f; }
    float GetAlpha() const { return m_alpha; }

private:
    State m_state = State::IDLE;
    float m_duration = 0.0f;
    float m_elapsed = 0.0f;
    float m_alpha = 0.0f;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_RENDER_FADE_HPP_
