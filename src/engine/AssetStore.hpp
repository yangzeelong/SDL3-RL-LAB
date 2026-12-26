#ifndef GAME2D_ENGINE_ASSET_STORE_HPP_
#define GAME2D_ENGINE_ASSET_STORE_HPP_

#include "engine/Common.hpp"
#include "engine/Error.hpp"

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>

#include <string>
#include <unordered_map>

namespace game2d {

// Owns and caches SDL_Texture assets loaded from disk (PNG/BMP) or created procedurally.
class AssetStore : public NonCopyable {
public:
    AssetStore() = default;
    ~AssetStore();

    Error Init(SDL_Renderer* renderer);
    Error DeInit();

    // Loads a PNG or BMP file via SDL3 SDL_LoadSurface and caches it under path.
    SDL_Texture* LoadTexture(const std::string& path);

    // Registers an existing surface as a cached texture under key (does not free surface).
    // Re-registering an existing key destroys the previous texture; pointers from GetTexture become invalid.
    SDL_Texture* CreateTextureFromSurface(const std::string& key, SDL_Surface* surface,
                                          SDL_ScaleMode scaleMode = SDL_SCALEMODE_NEAREST);

    SDL_Texture* GetTexture(const std::string& key) const;
    bool HasTexture(const std::string& key) const;

private:
    SDL_Renderer* m_renderer = nullptr;
    std::unordered_map<std::string, SDL_Texture*> m_textures;
};

}  // namespace game2d

#endif  // GAME2D_ENGINE_ASSET_STORE_HPP_
