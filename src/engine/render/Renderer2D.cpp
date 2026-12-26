#include "engine/render/Renderer2D.hpp"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_surface.h>

#include <cmath>
#include <vector>

namespace game2d {

Renderer2D::~Renderer2D() { DeInit(); }

Error Renderer2D::Init(SDL_Window* window, int logicalWidth, int logicalHeight) {
    if (!window) {
        return FAILED_TO_INIT;
    }

    DeInit();
    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        SDL_Log("Renderer2D: SDL_CreateRenderer failed: %s", SDL_GetError());
        return FAILED_TO_INIT;
    }

    SDL_SetRenderVSync(renderer, 1);
    if (Init(renderer, logicalWidth, logicalHeight) != SUCCESS) {
        m_renderer = nullptr;
        SDL_DestroyRenderer(renderer);
        return FAILED_TO_INIT;
    }

    return SUCCESS;
}

Error Renderer2D::Init(SDL_Renderer* renderer, int logicalWidth, int logicalHeight) {
    if (!renderer) {
        return FAILED_TO_INIT;
    }
    if (m_renderer == renderer) {
        m_logicalWidth = logicalWidth;
        m_logicalHeight = logicalHeight;
        SDL_SetRenderLogicalPresentation(m_renderer, logicalWidth, logicalHeight,
                                         SDL_LOGICAL_PRESENTATION_LETTERBOX);
        return SUCCESS;
    }

    DeInit();
    m_renderer = renderer;
    m_logicalWidth = logicalWidth;
    m_logicalHeight = logicalHeight;

    SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);
    if (!SDL_SetRenderLogicalPresentation(m_renderer, logicalWidth, logicalHeight,
                                          SDL_LOGICAL_PRESENTATION_LETTERBOX)) {
        SDL_Log("Renderer2D: SDL_SetRenderLogicalPresentation failed: %s", SDL_GetError());
    }

    return SUCCESS;
}

Error Renderer2D::DeInit() {
    if (m_renderer) {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }
    return SUCCESS;
}

void Renderer2D::BeginFrame(const Color& clearColor) {
    if (!m_renderer) {
        return;
    }
    SDL_SetRenderDrawColor(m_renderer, clearColor.r, clearColor.g, clearColor.b, clearColor.a);
    SDL_RenderClear(m_renderer);
}

void Renderer2D::EndFrame() {
    if (!m_renderer) {
        return;
    }
    SDL_RenderPresent(m_renderer);
}

void Renderer2D::DrawFilledRect(const glm::vec2& topLeft, const glm::vec2& size, const Color& color) const {
    if (!m_renderer) {
        return;
    }
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    const SDL_FRect rect{topLeft.x, topLeft.y, size.x, size.y};
    SDL_RenderFillRect(m_renderer, &rect);
}

void Renderer2D::DrawFilledRects(const SDL_FRect* rects, int count, const Color& color) const {
    if (!m_renderer || !rects || count <= 0) {
        return;
    }
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRects(m_renderer, rects, count);
}

void Renderer2D::DrawRect(const glm::vec2& topLeft, const glm::vec2& size, const Color& color) const {
    if (!m_renderer) {
        return;
    }
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    const SDL_FRect rect{topLeft.x, topLeft.y, size.x, size.y};
    SDL_RenderRect(m_renderer, &rect);
}

void Renderer2D::DrawLine(const glm::vec2& start, const glm::vec2& end, const Color& color) const {
    if (!m_renderer) {
        return;
    }
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    SDL_RenderLine(m_renderer, start.x, start.y, end.x, end.y);
}

void Renderer2D::DrawCircle(const glm::vec2& center, float radius, const Color& color, int segments) const {
    if (!m_renderer || radius <= 0.0f || segments < 3) {
        return;
    }
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    m_circlePoints.clear();
    m_circlePoints.reserve(static_cast<size_t>(segments) + 1);
    constexpr float kTwoPi = 6.28318530718f;
    for (int i = 0; i <= segments; ++i) {
        const float angle = (static_cast<float>(i) / static_cast<float>(segments)) * kTwoPi;
        m_circlePoints.push_back(
            SDL_FPoint{center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius});
    }
    SDL_RenderLines(m_renderer, m_circlePoints.data(), static_cast<int>(m_circlePoints.size()));
}

void Renderer2D::DrawFilledCircle(const glm::vec2& center, float radius, const Color& color, int segments) const {
    if (!m_renderer || radius <= 0.0f || segments < 3) {
        return;
    }
    const SDL_FColor fcolor{color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f};
    m_circleVertices.clear();
    m_circleIndices.clear();
    m_circleVertices.reserve(static_cast<size_t>(segments) + 1);
    m_circleIndices.reserve(static_cast<size_t>(segments) * 3);

    SDL_Vertex centerVertex{};
    centerVertex.position = SDL_FPoint{center.x, center.y};
    centerVertex.color = fcolor;
    m_circleVertices.push_back(centerVertex);

    constexpr float kTwoPi = 6.28318530718f;
    for (int i = 0; i < segments; ++i) {
        const float angle = (static_cast<float>(i) / static_cast<float>(segments)) * kTwoPi;
        SDL_Vertex v{};
        v.position = SDL_FPoint{center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius};
        v.color = fcolor;
        m_circleVertices.push_back(v);

        m_circleIndices.push_back(0);
        m_circleIndices.push_back(1 + i);
        m_circleIndices.push_back(1 + ((i + 1) % segments));
    }

    SDL_RenderGeometry(m_renderer, nullptr, m_circleVertices.data(), static_cast<int>(m_circleVertices.size()),
                       m_circleIndices.data(), static_cast<int>(m_circleIndices.size()));
}

void Renderer2D::DrawGrid(const glm::vec2& leftTop, const glm::vec2& rightBottom, float cellSize,
                          const Color& color) const {
    if (!m_renderer || cellSize <= 0.0f) {
        return;
    }
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    for (float x = leftTop.x; x <= rightBottom.x; x += cellSize) {
        SDL_RenderLine(m_renderer, x, leftTop.y, x, rightBottom.y);
    }
    for (float y = leftTop.y; y <= rightBottom.y; y += cellSize) {
        SDL_RenderLine(m_renderer, leftTop.x, y, rightBottom.x, y);
    }
}

void Renderer2D::DrawBoundary(const glm::vec2& leftTop, const glm::vec2& rightBottom, int thickness,
                              const Color& color) const {
    if (!m_renderer || thickness <= 0) {
        return;
    }
    SDL_SetRenderDrawColor(m_renderer, color.r, color.g, color.b, color.a);
    const float width = rightBottom.x - leftTop.x;
    const float height = rightBottom.y - leftTop.y;
    for (int i = 0; i < thickness; ++i) {
        const float fi = static_cast<float>(i);
        const SDL_FRect rect{leftTop.x - fi, leftTop.y - fi, width + 2.0f * fi, height + 2.0f * fi};
        SDL_RenderRect(m_renderer, &rect);
    }
}

void Renderer2D::DrawTexture(SDL_Texture* texture, const SDL_FRect* srcRect, const glm::vec2& topLeft,
                             const FSize& size, double rotationDegrees, bool flipHorizontal, const Color& tint) const {
    if (!m_renderer || !texture) {
        return;
    }
    SDL_SetTextureColorMod(texture, tint.r, tint.g, tint.b);
    SDL_SetTextureAlphaMod(texture, tint.a);

    const SDL_FRect dstRect{topLeft.x, topLeft.y, size.width, size.height};
    SDL_RenderTextureRotated(m_renderer, texture, srcRect, &dstRect, rotationDegrees, nullptr,
                             flipHorizontal ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

Error Renderer2D::SaveScreenshot(const std::string& path) const {
    if (!m_renderer || path.empty()) {
        return FAILED_TO_SAVE;
    }

    SDL_Surface* surface = SDL_RenderReadPixels(m_renderer, nullptr);
    if (!surface) {
        SDL_Log("Renderer2D: SDL_RenderReadPixels failed: %s", SDL_GetError());
        return FAILED_TO_SAVE;
    }

    const bool saved = SDL_SavePNG(surface, path.c_str());
    SDL_DestroySurface(surface);
    if (!saved) {
        SDL_Log("Renderer2D: SDL_SavePNG failed for '%s': %s", path.c_str(), SDL_GetError());
        return FAILED_TO_SAVE;
    }
    return SUCCESS;
}

}  // namespace game2d
