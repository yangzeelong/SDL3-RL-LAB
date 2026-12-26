#ifndef GAME2D_ENGINE_RENDER_RENDERER2D_HPP_
#define GAME2D_ENGINE_RENDER_RENDERER2D_HPP_

#include "engine/Common.hpp"
#include "engine/Define.hpp"
#include "engine/Error.hpp"

#include <SDL3/SDL_render.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace game2d {

// Wraps SDL_Renderer and provides 2D drawing primitives, textured sprites, and PNG screenshot capture.
class Renderer2D : public NonCopyable {
public:
    Renderer2D() = default;
    ~Renderer2D();

    Error Init(SDL_Window* window, int logicalWidth, int logicalHeight);
    // Takes ownership of an existing renderer. Does not touch vsync, so headless/software renderers stay fast.
    Error Init(SDL_Renderer* renderer, int logicalWidth, int logicalHeight);
    Error DeInit();

    void BeginFrame(const Color& clearColor);
    void EndFrame();

    void DrawFilledRect(const glm::vec2& topLeft, const glm::vec2& size, const Color& color) const;
    void DrawFilledRects(const SDL_FRect* rects, int count, const Color& color) const;
    void DrawRect(const glm::vec2& topLeft, const glm::vec2& size, const Color& color) const;
    void DrawLine(const glm::vec2& start, const glm::vec2& end, const Color& color) const;
    void DrawCircle(const glm::vec2& center, float radius, const Color& color, int segments = 24) const;
    void DrawFilledCircle(const glm::vec2& center, float radius, const Color& color, int segments = 24) const;

    void DrawGrid(const glm::vec2& leftTop, const glm::vec2& rightBottom, float cellSize, const Color& color) const;
    void DrawBoundary(const glm::vec2& leftTop, const glm::vec2& rightBottom, int thickness, const Color& color) const;

    void DrawTexture(SDL_Texture* texture, const SDL_FRect* srcRect, const glm::vec2& topLeft, const FSize& size,
                     double rotationDegrees = 0.0, bool flipHorizontal = false,
                     const Color& tint = Color{255, 255, 255, 255}) const;

    // Captures the current backbuffer before Present and writes it to a PNG file.
    Error SaveScreenshot(const std::string& path) const;

    SDL_Renderer* GetSDLRenderer() const { return m_renderer; }
    int GetLogicalWidth() const { return m_logicalWidth; }
    int GetLogicalHeight() const { return m_logicalHeight; }

private:
    SDL_Renderer* m_renderer = nullptr;
    int m_logicalWidth = kWindowWidth;
    int m_logicalHeight = kWindowHeight;
    // Reused per-call geometry buffers so hot drawing paths do not allocate every frame.
    mutable std::vector<SDL_Vertex> m_circleVertices;
    mutable std::vector<int> m_circleIndices;
    mutable std::vector<SDL_FPoint> m_circlePoints;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_RENDER_RENDERER2D_HPP_
