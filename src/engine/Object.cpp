#include "engine/Object.hpp"

#include <algorithm>

namespace game2d {

Error Object::Init() { return SUCCESS; }

Error Object::DeInit() {
    for (auto& child : m_children) {
        if (child) {
            child->DeInit();
        }
    }
    m_children.clear();
    m_sortedChildren.clear();
    return SUCCESS;
}

void Object::HandleEvent(const SDL_Event& event) {
    for (auto& child : m_children) {
        if (child && child->IsActive()) {
            child->HandleEvent(event);
        }
    }
}

void Object::Update(float deltaTime) {
    for (auto& child : m_children) {
        if (child && child->IsActive() && child->IsUpdateEnabled()) {
            child->Update(deltaTime);
        }
    }
    PurgeRemovedChildren();
}

void Object::Render() {
    m_sortedChildren.clear();
    for (auto& child : m_children) {
        if (child && child->IsActive()) {
            m_sortedChildren.push_back(child.get());
        }
    }
    std::stable_sort(m_sortedChildren.begin(), m_sortedChildren.end(), [](const Object* lhs, const Object* rhs) {
        const int lhsLayer = static_cast<int>(lhs->GetLayer());
        const int rhsLayer = static_cast<int>(rhs->GetLayer());
        if (lhsLayer != rhsLayer) {
            return lhsLayer < rhsLayer;
        }
        return lhs->GetRenderOrder() < rhs->GetRenderOrder();
    });
    for (Object* child : m_sortedChildren) {
        child->Render();
    }
}

void Object::AddChild(std::unique_ptr<Object> child) {
    if (child) {
        child->SetRenderer(m_renderer);
        m_children.push_back(std::move(child));
    }
}

void Object::ClearChildren() {
    for (auto& child : m_children) {
        if (child) {
            child->DeInit();
        }
    }
    m_children.clear();
    m_sortedChildren.clear();
}

void Object::SetRenderer(const Renderer2D* renderer) {
    m_renderer = renderer;
    for (auto& child : m_children) {
        if (child) {
            child->SetRenderer(renderer);
        }
    }
}

void Object::PurgeRemovedChildren() {
    auto it = std::remove_if(m_children.begin(), m_children.end(), [](const std::unique_ptr<Object>& child) {
        if (!child) {
            return true;
        }
        if (child->NeedRemove()) {
            child->DeInit();
            return true;
        }
        return false;
    });
    m_children.erase(it, m_children.end());
    m_sortedChildren.clear();
}

}  // namespace game2d
