#include "engine/AssetStore.hpp"

#include <SDL3/SDL_log.h>

namespace game2d {

AssetStore::~AssetStore() { DeInit(); }

Error AssetStore::Init(SDL_Renderer* renderer) {
    if (!renderer) {
        return FAILED_TO_INIT;
    }
    m_renderer = renderer;
    return SUCCESS;
}

Error AssetStore::DeInit() {
    for (auto& entry : m_textures) {
        if (entry.second) {
            SDL_DestroyTexture(entry.second);
        }
    }
    m_textures.clear();
    m_renderer = nullptr;
    return SUCCESS;
}

SDL_Texture* AssetStore::LoadTexture(const std::string& path) {
    if (!m_renderer) {
        return nullptr;
    }
    auto it = m_textures.find(path);
    if (it != m_textures.end()) {
        return it->second;
    }

    SDL_Surface* surface = SDL_LoadSurface(path.c_str());
    if (!surface) {
        SDL_Log("AssetStore: failed to load '%s': %s", path.c_str(), SDL_GetError());
        return nullptr;
    }

    SDL_Texture* texture = CreateTextureFromSurface(path, surface, SDL_SCALEMODE_NEAREST);
    SDL_DestroySurface(surface);
    return texture;
}

SDL_Texture* AssetStore::CreateTextureFromSurface(const std::string& key, SDL_Surface* surface,
                                                  SDL_ScaleMode scaleMode) {
    if (!m_renderer || !surface) {
        return nullptr;
    }

    auto it = m_textures.find(key);
    if (it != m_textures.end() && it->second) {
        SDL_DestroyTexture(it->second);
        it->second = nullptr;
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(m_renderer, surface);
    if (!texture) {
        SDL_Log("AssetStore: SDL_CreateTextureFromSurface failed for '%s': %s", key.c_str(), SDL_GetError());
        return nullptr;
    }

    SDL_SetTextureScaleMode(texture, scaleMode);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    m_textures[key] = texture;
    return texture;
}

SDL_Texture* AssetStore::GetTexture(const std::string& key) const {
    auto it = m_textures.find(key);
    return it != m_textures.end() ? it->second : nullptr;
}

bool AssetStore::HasTexture(const std::string& key) const {
    return m_textures.find(key) != m_textures.end();
}

}  // namespace game2d
