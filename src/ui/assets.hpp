#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include <string>
#include <unordered_map>

namespace balatro::ui {

constexpr int kScreenWidth = 480;
constexpr int kScreenHeight = 272;
constexpr int kCardW = 36;
constexpr int kCardH = 48;

struct CachedText {
    SDL_Texture* tex = nullptr;
    int w = 0;
    int h = 0;
};

enum class FontSize : uint8_t {
    Micro = 0,  // 9pt
    Tiny = 1,   // 11pt
    Small = 2,  // 12pt
    Medium = 3, // 16pt
    Large = 4   // 20pt
};

class Assets {
public:
    Assets() = default;
    ~Assets();

    bool load(SDL_Renderer* renderer);
    void unload();

    SDL_Texture* deck(bool highContrast = false) const {
        return (highContrast && texDeckHC_) ? texDeckHC_ : texDeck_;
    }
    SDL_Texture* enhancers() const { return texEnhancers_; }
    SDL_Texture* jokers0() const { return texJokers0_; }
    SDL_Texture* jokers1() const { return texJokers1_; }
    SDL_Texture* tarots() const { return texTarots_; }
    SDL_Texture* vouchers() const { return texVouchers_; }
    SDL_Texture* boosters() const { return texBoosters_; }
    SDL_Texture* tags() const { return texTags_; }
    SDL_Texture* stickers() const { return texStickers_; }
    SDL_Texture* buttons() const { return texButtons_; }
    SDL_Texture* githubIcon() const { return texGithub_; }
    SDL_Texture* shopSign() const { return texShopSign_; }
    SDL_Texture* logo() const { return texLogo_; }
    SDL_Texture* blindChips() const { return texBlindChips_; }
    SDL_Texture* chips() const { return texChips_; }
    SDL_Texture* uiAssets(bool highContrast = false) const {
        return (highContrast && texUiAssetsHC_) ? texUiAssetsHC_ : texUiAssets_;
    }
    SDL_Texture* trophy() const { return texTrophy_; }

    void drawText(const std::string& text, int x, int y, SDL_Color color,
                  FontSize size = FontSize::Small, bool centered = false, bool shadow = true);
    void drawTextWrapped(const std::string& text, int x, int y, int maxWidth, SDL_Color color,
                         FontSize size = FontSize::Small, bool centered = false, bool shadow = true,
                         int maxLines = 3);
    int measureTextWidth(const std::string& text, FontSize size = FontSize::Small) const;
    void clearTextCache();

private:
    SDL_Texture* loadTexture(const char* path);
    TTF_Font* getFont(FontSize size) const;
    int letterSpacing(FontSize size) const;
    SDL_Surface* renderTextSurface(TTF_Font* font, const std::string& text, SDL_Color color, int extraSpacing) const;

    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texDeck_ = nullptr;
    SDL_Texture* texDeckHC_ = nullptr;
    SDL_Texture* texEnhancers_ = nullptr;
    SDL_Texture* texJokers0_ = nullptr;
    SDL_Texture* texJokers1_ = nullptr;
    SDL_Texture* texTarots_ = nullptr;
    SDL_Texture* texVouchers_ = nullptr;
    SDL_Texture* texBoosters_ = nullptr;
    SDL_Texture* texTags_ = nullptr;
    SDL_Texture* texStickers_ = nullptr;
    SDL_Texture* texButtons_ = nullptr;
    SDL_Texture* texGithub_ = nullptr;
    SDL_Texture* texShopSign_ = nullptr;
    SDL_Texture* texLogo_ = nullptr;
    SDL_Texture* texBlindChips_ = nullptr;
    SDL_Texture* texChips_ = nullptr;
    SDL_Texture* texUiAssets_ = nullptr;
    SDL_Texture* texUiAssetsHC_ = nullptr;
    SDL_Texture* texTrophy_ = nullptr;

    TTF_Font* fontMicro_ = nullptr;
    TTF_Font* fontTiny_ = nullptr;
    TTF_Font* fontSmall_ = nullptr;
    TTF_Font* fontMed_ = nullptr;
    TTF_Font* fontLarge_ = nullptr;

    std::unordered_map<std::string, CachedText> textCache_;
};

} // namespace balatro::ui
