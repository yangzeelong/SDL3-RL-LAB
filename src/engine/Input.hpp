#ifndef GAME2D_ENGINE_INPUT_HPP_
#define GAME2D_ENGINE_INPUT_HPP_

#include "engine/Common.hpp"
#include "engine/Error.hpp"

#include <SDL3/SDL_events.h>
#include <glm/glm.hpp>

#include <unordered_set>

namespace game2d {

// Collects keyboard and mouse state. Demo mode can drive inputs programmatically.
class Input : public NonCopyable {
public:
    Error Init();
    void DeInit();

    void HandleEvent(const SDL_Event& event);

    // Clears per-frame edge triggers. Call once after each simulation step.
    void Update(float deltaTime);

    bool IsKeyDown(SDL_Keycode key) const;
    bool IsKeyTriggered(SDL_Keycode key) const;

    bool IsMouseLeftDown() const { return m_mouseLeftDown; }
    bool IsMouseLeftTriggered() const { return m_mouseLeftTriggered; }
    glm::vec2 GetMousePosition() const { return m_mousePosition; }

    void SetDemoMode(bool enabled) { m_demoMode = enabled; }
    bool IsDemoMode() const { return m_demoMode; }

    void SetDemoMousePosition(const glm::vec2& screenPos) { m_mousePosition = screenPos; }
    void SetDemoMouseLeftDown(bool down) { m_mouseLeftDown = down; }

private:
    std::unordered_set<SDL_Keycode> m_keysDown;
    std::unordered_set<SDL_Keycode> m_keysTriggered;
    glm::vec2 m_mousePosition{640.0f, 360.0f};
    bool m_mouseLeftDown = false;
    bool m_mouseLeftTriggered = false;
    bool m_demoMode = false;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_INPUT_HPP_
