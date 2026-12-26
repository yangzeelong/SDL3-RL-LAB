#ifndef GAME2D_ENGINE_OBJECT_SCREEN_HPP_
#define GAME2D_ENGINE_OBJECT_SCREEN_HPP_

#include "engine/Object.hpp"

#include <glm/glm.hpp>

namespace game2d {

// Object positioned in logical screen coordinates (top-left origin).
class ObjectScreen : public Object {
    using Parent = Object;

public:
    ObjectScreen();
    ~ObjectScreen() override = default;

    virtual void SetScreenPosition(const glm::vec2& screenPos) { m_screenPos = screenPos; }
    glm::vec2 GetScreenPosition() const { return m_screenPos; }

    virtual glm::vec2 GetWorldPosition() const { return glm::vec2(0.0f); }

protected:
    glm::vec2 m_screenPos{0.0f, 0.0f};
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_OBJECT_SCREEN_HPP_
