#include "assets.hpp"

#include <SDL2/SDL_image.h>
#include <cstdio>

namespace balatro::ui {

Assets::~Assets() {
    unload();
}

SDL_Texture* Assets::loadTexture(const char* path) {
    SDL_Surface* surface = IMG_Load(path);
    if (!surface) {
        return nullptr;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surface);
    SDL_FreeSurface(surface);
    return tex;
}

bool Assets::load(SDL_Renderer* renderer) {
    renderer_ = renderer;
    texDeck_ = loadTexture("assets/textures/deck.png");
    texEnhancers_ = loadTexture("assets/textures/enhancers.png");
    texJokers0_ = loadTexture("assets/textures/jokers_0.png");
    texJokers1_ = loadTexture("assets/textures/jokers_1.png");
    texTarots_ = loadTexture("assets/textures/tarots.png");
    texShopSign_ = loadTexture("assets/textures/shop_sign.png");
    texLogo_ = loadTexture("assets/textures/logo.png");
    texBlindChips_ = loadTexture("assets/textures/blind_chips.png");
    texChips_ = loadTexture("assets/textures/chips.png");
    texUiAssets_ = loadTexture("assets/textures/ui_assets.png");

    fontTiny_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 10);
    fontSmall_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 12);
    fontMed_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 16);
    fontLarge_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 20);

    return texDeck_ && texEnhancers_ && fontSmall_ && fontMed_;
}

void Assets::unload() {
    clearTextCache();
    auto destroyTex = [](SDL_Texture*& t) {
        if (t) { SDL_DestroyTexture(t); t = nullptr; }
    };
    auto closeFont = [](TTF_Font*& f) {
        if (f) { TTF_CloseFont(f); f = nullptr; }
    };

    destroyTex(texDeck_);
    destroyTex(texEnhancers_);
    destroyTex(texJokers0_);
    destroyTex(texJokers1_);
    destroyTex(texTarots_);
    destroyTex(texShopSign_);
    destroyTex(texLogo_);
    destroyTex(texBlindChips_);
    destroyTex(texChips_);
    destroyTex(texUiAssets_);

    closeFont(fontTiny_);
    closeFont(fontSmall_);
    closeFont(fontMed_);
    closeFont(fontLarge_);
}

void Assets::clearTextCache() {
    for (auto& kv : textCache_) {
        if (kv.second.tex) {
            SDL_DestroyTexture(kv.second.tex);
        }
    }
    textCache_.clear();
}

TTF_Font* Assets::getFont(FontSize size) const {
    switch (size) {
        case FontSize::Tiny:   return fontTiny_;
        case FontSize::Small:  return fontSmall_;
        case FontSize::Medium: return fontMed_;
        case FontSize::Large:  return fontLarge_;
    }
    return fontSmall_;
}

void Assets::drawText(const std::string& text, int x, int y, SDL_Color color,
                      FontSize size, bool centered, bool shadow) {
    TTF_Font* font = getFont(size);
    if (!font || text.empty() || !renderer_) return;

    if (textCache_.size() > 160) {
        clearTextCache();
    }

    auto fetchOrCreate = [&](SDL_Color c) -> const CachedText* {
        char keyBuf[32];
        std::snprintf(keyBuf, sizeof(keyBuf), "%u:%02x%02x%02x:",
                      static_cast<unsigned>(size), c.r, c.g, c.b);
        std::string key = std::string(keyBuf) + text;

        auto it = textCache_.find(key);
        if (it == textCache_.end()) {
            SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), c);
            if (!surf) return nullptr;
            SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surf);
            CachedText ct{tex, surf->w, surf->h};
            SDL_FreeSurface(surf);
            it = textCache_.emplace(std::move(key), ct).first;
        }
        return &it->second;
    };

    if (shadow) {
        if (const CachedText* sh = fetchOrCreate({12, 16, 20, 220})) {
            if (sh->tex) {
                SDL_Rect dst{(centered ? (x - sh->w / 2) : x) + 1, y + 1, sh->w, sh->h};
                SDL_RenderCopy(renderer_, sh->tex, nullptr, &dst);
            }
        }
    }

    if (const CachedText* ct = fetchOrCreate(color)) {
        if (ct->tex) {
            SDL_Rect dst{centered ? (x - ct->w / 2) : x, y, ct->w, ct->h};
            SDL_RenderCopy(renderer_, ct->tex, nullptr, &dst);
        }
    }
}

} // namespace balatro::ui
