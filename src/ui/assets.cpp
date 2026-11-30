#include "assets.hpp"

#include <SDL2/SDL_image.h>
#include <algorithm>
#include <cstdio>
#include <vector>

namespace balatro::ui {

namespace {

std::vector<Uint16> decodeUtf8ToU16(const std::string& text) {
    std::vector<Uint16> out;
    out.reserve(text.size());
    size_t i = 0;
    const size_t n = text.size();
    while (i < n) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        uint32_t cp = '?';
        if (c < 0x80) {
            cp = c;
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < n) {
            cp = ((c & 0x1F) << 6) | (static_cast<unsigned char>(text[i + 1]) & 0x3F);
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < n) {
            cp = ((c & 0x0F) << 12) |
                 ((static_cast<unsigned char>(text[i + 1]) & 0x3F) << 6) |
                 (static_cast<unsigned char>(text[i + 2]) & 0x3F);
            i += 3;
        } else if ((c & 0xF8) == 0xF0 && i + 3 < n) {
            cp = '?';
            i += 4;
        } else {
            cp = '?';
            i += 1;
        }
        out.push_back(static_cast<Uint16>(cp <= 0xFFFF ? cp : '?'));
    }
    return out;
}

void configurePixelFont(TTF_Font* font) {
    if (!font) return;
    TTF_SetFontHinting(font, TTF_HINTING_NONE);
    TTF_SetFontKerning(font, 0);
}

Uint8 sharpenAlpha(Uint8 a, bool crisp) {
    if (!crisp) return a;
    if (a < 40) return 0;
    const int boosted = (static_cast<int>(a) - 32) * 255 / 184;
    return static_cast<Uint8>(std::clamp(boosted, 0, 255));
}

} // namespace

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
    texDeckHC_ = loadTexture("assets/textures/deck_hc.png");
    texEnhancers_ = loadTexture("assets/textures/enhancers.png");
    texJokers0_ = loadTexture("assets/textures/jokers_0.png");
    texJokers1_ = loadTexture("assets/textures/jokers_1.png");
    texTarots_ = loadTexture("assets/textures/tarots.png");
    texVouchers_ = loadTexture("assets/textures/vouchers.png");
    texBoosters_ = loadTexture("assets/textures/boosters.png");
    texTags_ = loadTexture("assets/textures/tags.png");
    texStickers_ = loadTexture("assets/textures/stickers.png");
    texButtons_ = loadTexture("assets/textures/buttons.png");
    texGithub_ = loadTexture("assets/textures/github.png");
    texShopSign_ = loadTexture("assets/textures/shop_sign.png");
    texLogo_ = loadTexture("assets/textures/logo.png");
    texBlindChips_ = loadTexture("assets/textures/blind_chips.png");
    texChips_ = loadTexture("assets/textures/chips.png");
    texUiAssets_ = loadTexture("assets/textures/ui_assets.png");
    texUiAssetsHC_ = loadTexture("assets/textures/ui_assets_hc.png");
    texTrophy_ = loadTexture("assets/textures/trophy.png");

    fontMicro_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 9);
    fontTiny_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 11);
    fontSmall_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 12);
    fontMed_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 16);
    fontLarge_ = TTF_OpenFont("assets/fonts/m6x11plus.ttf", 20);

    configurePixelFont(fontMicro_);
    configurePixelFont(fontTiny_);
    configurePixelFont(fontSmall_);
    configurePixelFont(fontMed_);
    configurePixelFont(fontLarge_);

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
    destroyTex(texDeckHC_);
    destroyTex(texEnhancers_);
    destroyTex(texJokers0_);
    destroyTex(texJokers1_);
    destroyTex(texTarots_);
    destroyTex(texVouchers_);
    destroyTex(texBoosters_);
    destroyTex(texTags_);
    destroyTex(texStickers_);
    destroyTex(texButtons_);
    destroyTex(texGithub_);
    destroyTex(texShopSign_);
    destroyTex(texLogo_);
    destroyTex(texBlindChips_);
    destroyTex(texChips_);
    destroyTex(texUiAssets_);
    destroyTex(texUiAssetsHC_);
    destroyTex(texTrophy_);

    closeFont(fontMicro_);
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
        case FontSize::Micro:  return fontMicro_ ? fontMicro_ : fontTiny_;
        case FontSize::Tiny:   return fontTiny_;
        case FontSize::Small:  return fontSmall_;
        case FontSize::Medium: return fontMed_;
        case FontSize::Large:  return fontLarge_;
    }
    return fontSmall_;
}

int Assets::letterSpacing(FontSize size) const {
    switch (size) {
        case FontSize::Micro:  return 1;
        case FontSize::Tiny:   return 1;
        case FontSize::Small:  return 1;
        case FontSize::Medium: return 2;
        case FontSize::Large:  return 2;
    }
    return 1;
}

SDL_Surface* Assets::renderTextSurface(TTF_Font* font, const std::string& text,
                                       SDL_Color color, int extraSpacing) const {
    if (!font || text.empty()) return nullptr;

    const std::vector<Uint16> cps = decodeUtf8ToU16(text);
    if (cps.empty()) return nullptr;

    const int fontH = std::max(1, TTF_FontHeight(font));
    const bool crispMode = (fontH <= 18);
    const int spaceAdvance = (fontH <= 14) ? 4 : ((fontH <= 18) ? 5 : 6);

    struct RenderedGlyph {
        SDL_Surface* surf = nullptr;
        int trimL = 0;
        int trimR = -1;
        int advance = 0;
    };

    std::vector<RenderedGlyph> glyphs;
    glyphs.reserve(cps.size());

    int totalW = 0;
    int maxH = fontH;

    for (size_t idx = 0; idx < cps.size(); ++idx) {
        const Uint16 ch = cps[idx];
        RenderedGlyph rg{};
        if (ch == ' ') {
            int adv = spaceAdvance;
            int minx = 0, maxx = 0, miny = 0, maxy = 0, mAdv = 0;
            if (TTF_GlyphMetrics(font, ch, &minx, &maxx, &miny, &maxy, &mAdv) == 0) {
                adv = std::max(spaceAdvance, mAdv);
            }
            rg.advance = adv;
            totalW += adv;
            glyphs.push_back(rg);
            continue;
        }

        SDL_Surface* gs = TTF_RenderGlyph_Blended(font, ch, color);
        if (!gs) {
            rg.advance = spaceAdvance;
            totalW += rg.advance;
            glyphs.push_back(rg);
            continue;
        }

        if (gs->h > maxH) maxH = gs->h;

        // Find tight horizontal bounds of visible pixels to guarantee clean, uniform tracking
        int left = gs->w;
        int right = -1;
        if (SDL_MUSTLOCK(gs)) SDL_LockSurface(gs);
        const Uint8* base = static_cast<const Uint8*>(gs->pixels);
        for (int y = 0; y < gs->h; ++y) {
            const Uint32* row = reinterpret_cast<const Uint32*>(base + y * gs->pitch);
            for (int x = 0; x < gs->w; ++x) {
                Uint8 r = 0, g = 0, b = 0, a = 0;
                SDL_GetRGBA(row[x], gs->format, &r, &g, &b, &a);
                if (sharpenAlpha(a, crispMode) >= 48) {
                    if (x < left) left = x;
                    if (x > right) right = x;
                }
            }
        }
        if (SDL_MUSTLOCK(gs)) SDL_UnlockSurface(gs);

        if (right < left) {
            // Blank glyph fallback
            int minx = 0, maxx = 0, miny = 0, maxy = 0, mAdv = 0;
            int adv = spaceAdvance;
            if (TTF_GlyphMetrics(font, ch, &minx, &maxx, &miny, &maxy, &mAdv) == 0 && mAdv > 0) {
                adv = mAdv;
            }
            SDL_FreeSurface(gs);
            rg.advance = adv;
            totalW += adv;
        } else {
            rg.surf = gs;
            rg.trimL = left;
            rg.trimR = right;
            const int visW = right - left + 1;
            const bool nextIsSpace = (idx + 1 < cps.size() && cps[idx + 1] == ' ');
            const bool isLast = (idx + 1 == cps.size());
            rg.advance = visW + ((isLast || nextIsSpace) ? 0 : extraSpacing);
            totalW += rg.advance;
        }
        glyphs.push_back(rg);
    }

    if (totalW <= 0) {
        for (auto& g : glyphs) if (g.surf) SDL_FreeSurface(g.surf);
        return nullptr;
    }
    if (totalW > 512) {
        totalW = 512; // PSP GU hardware texture width limit
    }

    SDL_Surface* out = SDL_CreateRGBSurface(0, totalW, maxH, 32,
                                            0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0xFF000000u);
    if (!out) {
        for (auto& g : glyphs) if (g.surf) SDL_FreeSurface(g.surf);
        return nullptr;
    }
    SDL_SetSurfaceBlendMode(out, SDL_BLENDMODE_BLEND);
    SDL_FillRect(out, nullptr, 0);

    if (SDL_MUSTLOCK(out)) SDL_LockSurface(out);
    Uint8* outBase = static_cast<Uint8*>(out->pixels);

    int penX = 0;
    for (auto& g : glyphs) {
        if (g.surf && g.trimR >= g.trimL) {
            SDL_Surface* gs = g.surf;
            if (SDL_MUSTLOCK(gs)) SDL_LockSurface(gs);
            const Uint8* srcBase = static_cast<const Uint8*>(gs->pixels);
            const int copyH = std::min(gs->h, maxH);
            for (int y = 0; y < copyH; ++y) {
                const Uint32* srcRow = reinterpret_cast<const Uint32*>(srcBase + y * gs->pitch);
                Uint32* dstRow = reinterpret_cast<Uint32*>(outBase + y * out->pitch);
                for (int sx = g.trimL; sx <= g.trimR; ++sx) {
                    const int dx = penX + (sx - g.trimL);
                    if (dx < 0 || dx >= totalW) continue;
                    Uint8 r = 0, gg = 0, b = 0, a = 0;
                    SDL_GetRGBA(srcRow[sx], gs->format, &r, &gg, &b, &a);
                    const Uint8 sa = sharpenAlpha(a, crispMode);
                    if (sa > 0) {
                        dstRow[dx] = SDL_MapRGBA(out->format, color.r, color.g, color.b,
                                                 static_cast<Uint8>((static_cast<int>(sa) * color.a) / 255));
                    }
                }
            }
            if (SDL_MUSTLOCK(gs)) SDL_UnlockSurface(gs);
        }
        penX += g.advance;
        if (g.surf) SDL_FreeSurface(g.surf);
    }

    if (SDL_MUSTLOCK(out)) SDL_UnlockSurface(out);
    return out;
}

int Assets::measureTextWidth(const std::string& text, FontSize size) const {
    TTF_Font* font = getFont(size);
    if (!font || text.empty()) return 0;

    const std::vector<Uint16> cps = decodeUtf8ToU16(text);
    const int fontH = std::max(1, TTF_FontHeight(font));
    const int extra = letterSpacing(size);
    const int spaceAdvance = (fontH <= 14) ? 4 : ((fontH <= 18) ? 5 : 6);

    int totalW = 0;
    for (size_t i = 0; i < cps.size(); ++i) {
        const Uint16 ch = cps[i];
        int minx = 0, maxx = 0, miny = 0, maxy = 0, adv = 0;
        if (ch == ' ') {
            if (TTF_GlyphMetrics(font, ch, &minx, &maxx, &miny, &maxy, &adv) == 0) {
                totalW += std::max(spaceAdvance, adv);
            } else {
                totalW += spaceAdvance;
            }
            continue;
        }
        int gw = spaceAdvance;
        if (TTF_GlyphMetrics(font, ch, &minx, &maxx, &miny, &maxy, &adv) == 0) {
            const int bboxW = std::max(1, maxx - minx);
            gw = std::max(1, bboxW);
        }
        const bool nextIsSpace = (i + 1 < cps.size() && cps[i + 1] == ' ');
        const bool isLast = (i + 1 == cps.size());
        totalW += gw + ((isLast || nextIsSpace) ? 0 : extra);
    }
    return totalW;
}

void Assets::drawText(const std::string& text, int x, int y, SDL_Color color,
                      FontSize size, bool centered, bool shadow) {
    TTF_Font* font = getFont(size);
    if (!font || text.empty() || !renderer_) return;

    if (textCache_.size() > 240) {
        clearTextCache();
    }

    const int extra = letterSpacing(size);

    char keyBuf[16];
    std::snprintf(keyBuf, sizeof(keyBuf), "%u:", static_cast<unsigned>(size));
    std::string key = std::string(keyBuf) + text;

    auto it = textCache_.find(key);
    if (it == textCache_.end()) {
        SDL_Surface* surf = renderTextSurface(font, text, {255, 255, 255, 255}, extra);
        if (!surf) return;
        SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer_, surf);
        if (tex) {
            SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        }
        CachedText ct{tex, surf->w, surf->h};
        SDL_FreeSurface(surf);
        it = textCache_.emplace(std::move(key), ct).first;
    }

    const CachedText& ct = it->second;
    if (!ct.tex) return;

    const int baseX = centered ? (x - ct.w / 2) : x;

    if (shadow) {
        const Uint8 shAlpha = static_cast<Uint8>((220 * static_cast<int>(color.a)) / 255);
        SDL_SetTextureColorMod(ct.tex, 12, 16, 20);
        SDL_SetTextureAlphaMod(ct.tex, shAlpha);
        SDL_Rect dst{baseX + 1, y + 1, ct.w, ct.h};
        SDL_RenderCopy(renderer_, ct.tex, nullptr, &dst);
    }

    SDL_SetTextureColorMod(ct.tex, color.r, color.g, color.b);
    SDL_SetTextureAlphaMod(ct.tex, color.a);
    SDL_Rect dst{baseX, y, ct.w, ct.h};
    SDL_RenderCopy(renderer_, ct.tex, nullptr, &dst);
}

void Assets::drawTextWrapped(const std::string& text, int x, int y, int maxWidth, SDL_Color color,
                             FontSize size, bool centered, bool shadow, int maxLines) {
    TTF_Font* font = getFont(size);
    if (!font || text.empty() || !renderer_ || maxWidth <= 8 || maxLines <= 0) return;

    int lineH = TTF_FontHeight(font);
    if (lineH < 10) lineH = 12;

    std::vector<std::string> lines;
    std::string cur;
    size_t pos = 0;
    while (pos < text.size()) {
        while (pos < text.size() && text[pos] == ' ') ++pos;
        if (pos >= text.size()) break;
        size_t next = text.find(' ', pos);
        if (next == std::string::npos) next = text.size();
        const std::string word = text.substr(pos, next - pos);
        pos = next;

        const std::string candidate = cur.empty() ? word : (cur + " " + word);
        const int tw = measureTextWidth(candidate, size);
        if (tw <= maxWidth || cur.empty()) {
            cur = candidate;
        } else {
            lines.push_back(cur);
            cur = word;
            if (static_cast<int>(lines.size()) >= maxLines - 1) {
                // Gather remaining words on last line
                if (pos < text.size()) {
                    std::string rest = cur + text.substr(pos);
                    int rw = measureTextWidth(rest, size);
                    while (rw > maxWidth && rest.size() > 4) {
                        rest.pop_back();
                        rw = measureTextWidth(rest + "...", size);
                    }
                    if (rest.size() < (cur.size() + text.size() - pos)) rest += "...";
                    cur = rest;
                }
                break;
            }
        }
    }
    if (!cur.empty() && static_cast<int>(lines.size()) < maxLines) {
        lines.push_back(cur);
    }

    for (size_t i = 0; i < lines.size(); ++i) {
        drawText(lines[i], x, y + static_cast<int>(i) * (lineH + 1), color, size, centered, shadow);
    }
}

} // namespace balatro::ui
