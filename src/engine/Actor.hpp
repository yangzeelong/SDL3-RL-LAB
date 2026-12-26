#ifndef GAME2D_ENGINE_ACTOR_HPP_
#define GAME2D_ENGINE_ACTOR_HPP_

#include "engine/ObjectWorld.hpp"

namespace game2d {

// Movable world entity with velocity, speed, and health points.
class Actor : public ObjectWorld {
    using Parent = ObjectWorld;

public:
    ~Actor() override = default;

    float GetSpeed() const { return m_speed; }
    void SetSpeed(float speed) { m_speed = speed; }

    const glm::vec2& GetVelocity() const { return m_velocity; }
    void SetVelocity(const glm::vec2& velocity) { m_velocity = velocity; }

    int GetHealth() const { return m_health; }
    int GetMaxHealth() const { return m_maxHealth; }
    void SetMaxHealth(int maxHealth) {
        m_maxHealth = maxHealth;
        m_health = maxHealth;
    }

    bool IsAlive() const { return m_health > 0; }

protected:
    float m_speed = 240.0f;
    glm::vec2 m_velocity{0.0f, 0.0f};
    int m_health = 100;
    int m_maxHealth = 100;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_ACTOR_HPP_
