#include "engine/Input.hpp"

namespace game2d {

Error Input::Init() { return SUCCESS; }

void Input::DeInit() {
    m_keysDown.clear();
    m_keysTriggered.clear();
    m_mousePosition = glm::vec2(640.0f, 360.0f);
    m_mouseLeftDown = false;
    m_mouseLeftTriggered = false;
    m_demoMode = false;
}

void Input::HandleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
            m_keysDown.insert(event.key.key);
            if (!event.key.repeat) {
                m_keysTriggered.insert(event.key.key);
            }
            break;
        case SDL_EVENT_KEY_UP:
            m_keysDown.erase(event.key.key);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            if (!m_demoMode) {
                m_mousePosition.x = event.motion.x;
                m_mousePosition.y = event.motion.y;
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (!m_demoMode && event.button.button == SDL_BUTTON_LEFT) {
                m_mouseLeftDown = true;
                m_mouseLeftTriggered = true;
                m_mousePosition.x = event.button.x;
                m_mousePosition.y = event.button.y;
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (!m_demoMode && event.button.button == SDL_BUTTON_LEFT) {
                m_mouseLeftDown = false;
            }
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
        case SDL_EVENT_WINDOW_MINIMIZED:
        case SDL_EVENT_WINDOW_HIDDEN:
            // The window can no longer receive key-up events, so drop all held state to avoid stuck input.
            m_keysDown.clear();
            m_keysTriggered.clear();
            m_mouseLeftDown = false;
            m_mouseLeftTriggered = false;
            break;
        default:
            break;
    }
}

void Input::Update(float deltaTime) {
    (void)deltaTime;
    m_keysTriggered.clear();
    m_mouseLeftTriggered = false;
}

bool Input::IsKeyDown(SDL_Keycode key) const { return m_keysDown.find(key) != m_keysDown.end(); }

bool Input::IsKeyTriggered(SDL_Keycode key) const { return m_keysTriggered.find(key) != m_keysTriggered.end(); }

}  // namespace game2d
