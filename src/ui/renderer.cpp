#include "renderer.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace balatro::ui {

namespace {
const SDL_Color kColWhite{245, 245, 240, 255};
const SDL_Color kColMuted{172, 186, 194, 255};
const SDL_Color kColGold{255, 206, 72, 255};
const SDL_Color kColBlue{86, 178, 255, 255};
const SDL_Color kColRed{255, 92, 84, 255};
const SDL_Color kColGreen{96, 218, 134, 255};
const SDL_Color kColPanel{28, 34, 42, 245};
const SDL_Color kColSubPanel{20, 24, 30, 255};
const SDL_Color kColBorder{72, 84, 98, 255};
} // namespace

GameRenderer::GameRenderer(SDL_Renderer* sdl, Assets& assets)
    : r_(sdl), assets_(assets) {}

void GameRenderer::drawPanel(int x, int y, int w, int h, SDL_Color fill, SDL_Color border) {
    SDL_Rect rect{x, y, w, h};
    SDL_SetRenderDrawColor(r_, fill.r, fill.g, fill.b, fill.a);
    SDL_RenderFillRect(r_, &rect);
    SDL_SetRenderDrawColor(r_, border.r, border.g, border.b, border.a);
    SDL_RenderDrawRect(r_, &rect);
}

void GameRenderer::drawLobbyBackground(float time) {
    // Signature Balatro crimson-and-navy swirling lobby palette (PSP-friendly)
    SDL_SetRenderDrawColor(r_, 118, 26, 36, 255);
    SDL_RenderClear(r_);

    const int shiftA = static_cast<int>(std::fmod(time * 18.0f, 40.0f));
    SDL_SetRenderDrawColor(r_, 34, 62, 108, 145);
    for (int x = -40 + shiftA; x < kScreenWidth + 40; x += 40) {
        SDL_Rect band{x, 0, 18, kScreenHeight};
        SDL_RenderFillRect(r_, &band);
    }

    const int shiftB = static_cast<int>(std::fmod(time * 10.0f, 36.0f));
    SDL_SetRenderDrawColor(r_, 168, 42, 48, 90);
    for (int y = -36 + shiftB; y < kScreenHeight + 36; y += 36) {
        SDL_Rect band{0, y, kScreenWidth, 14};
        SDL_RenderFillRect(r_, &band);
    }

    // Subtle dark vignette border
    SDL_Rect outer{6, 6, kScreenWidth - 12, kScreenHeight - 12};
    SDL_SetRenderDrawColor(r_, 24, 14, 22, 180);
    SDL_RenderDrawRect(r_, &outer);
}

void GameRenderer::drawMainMenu(const UIAnimator& anim, const LobbyUIState& lobby) {
    drawLobbyBackground(anim.time());

    const float t = anim.time();
    const int logoBob = static_cast<int>(std::sin(t * 2.2f) * 4.0f);
    const int cardBobL = static_cast<int>(std::sin(t * 2.6f + 1.1f) * 5.0f);
    const int cardBobR = static_cast<int>(std::sin(t * 2.6f + 3.2f) * 5.0f);

    // Floating Ace of Spades on the left
    Card ace{};
    ace.rank = Rank::Ace;
    ace.suit = Suit::Spades;
    drawCard(ace, 68, 66 + cardBobL, false, false, false);

    // Floating Jimbo Joker on the right
    drawJokerSprite(JokerId::Joker, kScreenWidth - 68 - kCardW, 66 + cardBobR, false, false);

    // Balatro Logo centered at top
    if (SDL_Texture* logo = assets_.logo()) {
        SDL_Rect dst{(kScreenWidth - 168) / 2, 22 + logoBob, 168, 109};
        SDL_RenderCopy(r_, logo, nullptr, &dst);
    } else {
        assets_.drawText("BALATRO", kScreenWidth / 2, 54 + logoBob, kColGold, FontSize::Large, true);
    }

    // Roguelite Profile Stats bar
    drawPanel(54, 140, 372, 18, {20, 24, 32, 220}, {214, 168, 52, 200});
    const std::string statsLine =
        "Best Ante: " + std::to_string(lobby.profile.bestAnte) +
        "  |  Best Hand: " + std::to_string(lobby.profile.bestHandScore) +
        "  |  Wins: " + std::to_string(lobby.profile.totalWins) +
        "  |  Jokers: " + std::to_string(lobby.profile.discoveredJokerCount()) + "/150";
    assets_.drawText(statsLine, kScreenWidth / 2, 143, kColGold, FontSize::Tiny, true);

    // Classic Balatro bottom button dock (4 buttons if a mid-run save exists, else 3)
    const bool hasSave = lobby.runSave.valid;
    drawPanel(36, 170, 408, 62, {24, 30, 38, 238}, {78, 92, 108, 255});

    struct MenuBtn {
        const char* label;
        std::string sub;
        SDL_Color fill;
        SDL_Color border;
    };

    if (hasSave) {
        const std::string saveSub = "Ante " + std::to_string(lobby.runSave.ante) +
                                    "  $" + std::to_string(lobby.runSave.money);
        const MenuBtn btns[4] = {
            {"CONTINUE",   saveSub, {40, 148, 76, 255},  {126, 232, 158, 255}},
            {"NEW RUN",    "",      {32, 114, 216, 255}, {132, 200, 255, 255}},
            {"COLLECTION", "",      {214, 132, 34, 255}, {255, 208, 116, 255}},
            {"QUIT",       "",      {204, 52, 46, 255},  {255, 136, 128, 255}},
        };
        for (int i = 0; i < 4; ++i) {
            const bool sel = (lobby.menuCursor == i);
            const int bw = 92;
            const int bh = 40;
            const int bx = 46 + i * 99;
            const int by = 181 - (sel ? 3 : 0);

            drawPanel(bx, by, bw, bh, btns[i].fill, sel ? kColGold : btns[i].border);
            if (sel) {
                SDL_Rect r2{bx - 2, by - 2, bw + 4, bh + 4};
                SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
                SDL_RenderDrawRect(r_, &r2);
            }
            if (!btns[i].sub.empty()) {
                assets_.drawText(btns[i].label, bx + bw / 2, by + 6, kColWhite, FontSize::Small, true);
                assets_.drawText(btns[i].sub, bx + bw / 2, by + 22, kColGold, FontSize::Tiny, true);
            } else {
                assets_.drawText(btns[i].label, bx + bw / 2, by + 13, kColWhite, FontSize::Small, true);
            }
        }
    } else {
        const MenuBtn btns[3] = {
            {"PLAY",       "", {32, 114, 216, 255}, {132, 200, 255, 255}},
            {"COLLECTION", "", {214, 132, 34, 255}, {255, 208, 116, 255}},
            {"QUIT",       "", {204, 52, 46, 255},  {255, 136, 128, 255}},
        };
        for (int i = 0; i < 3; ++i) {
            const bool sel = (lobby.menuCursor == i);
            const int bw = 114;
            const int bh = 38;
            const int bx = 58 + i * 125;
            const int by = 182 - (sel ? 3 : 0);

            drawPanel(bx, by, bw, bh, btns[i].fill, sel ? kColGold : btns[i].border);
            if (sel) {
                SDL_Rect r2{bx - 2, by - 2, bw + 4, bh + 4};
                SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
                SDL_RenderDrawRect(r_, &r2);
            }
            assets_.drawText(btns[i].label, bx + bw / 2, by + 11, kColWhite, FontSize::Medium, true);
        }
    }

    // Footer hints
    assets_.drawText("D-PAD: Select   |   [X] Confirm   |   SELECT: Mute   |   START: Exit",
                     kScreenWidth / 2, 246, kColWhite, FontSize::Tiny, true);
    assets_.drawText("v0.8", kScreenWidth - 16, 254, kColMuted, FontSize::Tiny, true);
}

void GameRenderer::drawDeckSelect(const UIAnimator& anim, const LobbyUIState& lobby) {
    drawLobbyBackground(anim.time());

    drawPanel(48, 18, 384, 236, {24, 30, 38, 245}, kColGold);
    assets_.drawText("NEW RUN - SELECT DECK", kScreenWidth / 2, 28, kColGold, FontSize::Medium, true);

    const DeckType dt = static_cast<DeckType>(lobby.deckCursor % static_cast<int>(DeckType::Count));
    const DeckDef& def = getDeckDef(dt);

    // Draw deck card backs (prev, current large, next)
    if (SDL_Texture* enh = assets_.enhancers()) {
        const int prevIdx = (lobby.deckCursor + static_cast<int>(DeckType::Count) - 1) % static_cast<int>(DeckType::Count);
        const int nextIdx = (lobby.deckCursor + 1) % static_cast<int>(DeckType::Count);
        const DeckDef& prevDef = getDeckDef(static_cast<DeckType>(prevIdx));
        const DeckDef& nextDef = getDeckDef(static_cast<DeckType>(nextIdx));

        SDL_SetTextureColorMod(enh, 150, 150, 150);
        SDL_Rect pSrc{prevDef.spriteCol * kCardW, prevDef.spriteRow * kCardH, kCardW, kCardH};
        SDL_Rect pDst{134, 76, kCardW, kCardH};
        SDL_RenderCopy(r_, enh, &pSrc, &pDst);

        SDL_Rect nSrc{nextDef.spriteCol * kCardW, nextDef.spriteRow * kCardH, kCardW, kCardH};
        SDL_Rect nDst{kScreenWidth - 134 - kCardW, 76, kCardW, kCardH};
        SDL_RenderCopy(r_, enh, &nSrc, &nDst);
        SDL_SetTextureColorMod(enh, 255, 255, 255);

        // Selected deck card back scaled 1.5x (54x72)
        const int bob = static_cast<int>(std::sin(anim.time() * 3.0f) * 3.0f);
        const int cw = 54, ch = 72;
        const int cx = (kScreenWidth - cw) / 2;
        const int cy = 62 + bob;
        SDL_Rect sh{cx + 3, cy + 4, cw, ch};
        SDL_SetRenderDrawColor(r_, 0, 0, 0, 120);
        SDL_RenderFillRect(r_, &sh);

        SDL_Rect cSrc{def.spriteCol * kCardW, def.spriteRow * kCardH, kCardW, kCardH};
        SDL_Rect cDst{cx, cy, cw, ch};
        SDL_RenderCopy(r_, enh, &cSrc, &cDst);

        SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
        SDL_Rect hl{cx - 2, cy - 2, cw + 4, ch + 4};
        SDL_RenderDrawRect(r_, &hl);
    }

    assets_.drawText("<  " + std::string(def.name) + "  >  (Wins: " +
                     std::to_string(lobby.profile.deckWins[static_cast<std::size_t>(dt)]) + ")",
                     kScreenWidth / 2, 144, kColWhite, FontSize::Medium, true);

    drawPanel(78, 168, 324, 34, kColSubPanel, kColBorder);
    assets_.drawText(def.description, kScreenWidth / 2, 179, kColGold, FontSize::Small, true);

    drawPanel(116, 214, 118, 26, {32, 114, 216, 255}, {132, 200, 255, 255});
    assets_.drawText("[X] START RUN", 175, 220, kColWhite, FontSize::Small, true);

    drawPanel(246, 214, 118, 26, {184, 52, 48, 255}, {255, 136, 128, 255});
    assets_.drawText("[O] BACK", 305, 220, kColWhite, FontSize::Small, true);
}

void GameRenderer::drawCollection(const UIAnimator& anim, const LobbyUIState& lobby) {
    drawLobbyBackground(anim.time());

    drawPanel(12, 10, 456, 252, {24, 30, 38, 246}, kColBorder);

    const bool isJokers = (lobby.collectionTab == 0);
    const int cols = 10;
    const int perPage = 20;
    const int total = isJokers ? totalJokerCount() : static_cast<int>(ConsumableId::Count);
    const int totalPages = std::max(1, (total + perPage - 1) / perPage);
    const int curPage = std::clamp(lobby.collectionCursor / perPage, 0, totalPages - 1);
    const int pageStart = curPage * perPage;
    const int pageEnd = std::min(total, pageStart + perPage);

    // Tabs
    drawPanel(22, 18, 162, 22, isJokers ? SDL_Color{32, 114, 216, 255} : kColSubPanel,
              isJokers ? kColGold : kColBorder);
    assets_.drawText("L: JOKERS (" + std::to_string(totalJokerCount()) + ") " +
                     std::to_string(curPage + 1) + "/" + std::to_string(totalPages),
                     103, 23, kColWhite, FontSize::Tiny, true);

    drawPanel(188, 18, 154, 22, !isJokers ? SDL_Color{174, 82, 184, 255} : kColSubPanel,
              !isJokers ? kColGold : kColBorder);
    assets_.drawText("R: PLANETS & TAROTS (16)", 265, 23, kColWhite, FontSize::Tiny, true);

    drawPanel(376, 18, 82, 22, {184, 52, 48, 255}, {255, 136, 128, 255});
    assets_.drawText("[O] BACK", 417, 23, kColWhite, FontSize::Tiny, true);

    for (int i = pageStart; i < pageEnd; ++i) {
        const int localIdx = i - pageStart;
        const int r = localIdx / cols;
        const int c = localIdx % cols;
        const int sx = 28 + c * 43;
        const int sy = 50 + r * 56;
        const bool focused = (i == lobby.collectionCursor);

        if (isJokers) {
            drawJokerSprite(static_cast<JokerId>(i), sx, sy, focused, false);
        } else {
            drawConsumableSprite(static_cast<ConsumableId>(i), sx, sy, focused);
        }
    }

    // Selected item details bar
    drawPanel(22, 198, 436, 54, kColSubPanel, kColGold);
    if (isJokers && lobby.collectionCursor < totalJokerCount()) {
        const auto& d = getJokerDef(static_cast<JokerId>(lobby.collectionCursor));
        static constexpr const char* kRarityNames[5] = {"", "Common", "Uncommon", "Rare", "Legendary"};
        const char* rName = (d.rarity >= 1 && d.rarity <= 4) ? kRarityNames[d.rarity] : "Common";
        assets_.drawText("#" + std::to_string(lobby.collectionCursor + 1) + " " + d.name +
                         " [" + rName + "]  ($" + std::to_string(d.cost) + ")",
                         240, 204, kColGold, FontSize::Medium, true);
        assets_.drawText(d.description, 240, 228, kColWhite, FontSize::Small, true);
    } else if (!isJokers && lobby.collectionCursor < static_cast<int>(ConsumableId::Count)) {
        const auto& d = getConsumableDef(static_cast<ConsumableId>(lobby.collectionCursor));
        const char* kindStr = (d.kind == ConsumableKind::Planet) ? "[Planet] " : "[Tarot] ";
        assets_.drawText(std::string(kindStr) + d.name + "   ($" + std::to_string(d.cost) + ")",
                         240, 204, kColGold, FontSize::Medium, true);
        assets_.drawText(d.description, 240, 228, kColWhite, FontSize::Small, true);
    }
}

void GameRenderer::drawBlindSelect(const GameState& game, const UIAnimator& anim) {
    drawBackground(anim.time());
    drawSidebar(game, anim);
    drawJokerAndConsumableTrays(game, anim, FocusZone::Hand, -1);

    // 3 Blind cards side by side for current Ante
    const BlindType types[3] = {BlindType::Small, BlindType::Big, BlindType::Boss};
    const int curIdx = static_cast<int>(game.blindType());

    for (int i = 0; i < 3; ++i) {
        const BlindInfo bi = createBlindInfo(game.ante(), types[i]);
        const int bx = 130 + i * 116;
        const int by = (i == curIdx) ? 74 : 84;
        const int bw = 110;
        const int bh = (i == curIdx) ? 162 : 148;

        SDL_Color headerCol{36, 76, 114, 255};
        if (i == 1) headerCol = {138, 80, 26, 255};
        if (i == 2) headerCol = {124, 34, 62, 255};

        const bool isActive = (i == curIdx);
        const bool isPast = (i < curIdx);

        drawPanel(bx, by, bw, bh, isPast ? SDL_Color{20, 24, 28, 200} : kColPanel,
                  isActive ? kColGold : kColBorder);
        drawPanel(bx + 4, by + 4, bw - 8, 22, isPast ? SDL_Color{34, 40, 46, 220} : headerCol,
                  isActive ? kColGold : kColBorder);
        assets_.drawText(bi.name, bx + bw / 2, by + 9, kColWhite, FontSize::Tiny, true);

        if (SDL_Texture* bChips = assets_.blindChips()) {
            const int idx = bi.chipIconIndex;
            SDL_Rect src{(idx % 8) * 24, (idx / 8) * 24, 24, 24};
            SDL_Rect dst{bx + (bw - 28) / 2, by + 34, 28, 28};
            SDL_RenderCopy(r_, bChips, &src, &dst);
        }

        assets_.drawText("Score at least", bx + bw / 2, by + 64, kColMuted, FontSize::Tiny, true);
        assets_.drawText(std::to_string(bi.targetScore), bx + bw / 2, by + 75, kColRed, FontSize::Medium, true);
        assets_.drawText("Reward: $" + std::to_string(bi.rewardMoney), bx + bw / 2, by + 95, kColGold, FontSize::Tiny, true);
        if (i == 2) {
            assets_.drawText(bi.description, bx + bw / 2, by + 106, {255, 168, 178, 255}, FontSize::Tiny, true);
        }

        if (isPast) {
            assets_.drawText("DEFEATED", bx + bw / 2, by + 124, kColGreen, FontSize::Small, true);
        } else if (isActive) {
            drawPanel(bx + 10, by + 118, bw - 20, 20, {32, 114, 216, 255}, {132, 200, 255, 255});
            assets_.drawText("[X] SELECT", bx + bw / 2, by + 122, kColWhite, FontSize::Tiny, true);

            if (i < 2) {
                drawPanel(bx + 10, by + 141, bw - 20, 16, {184, 52, 48, 255}, {255, 136, 128, 255});
                assets_.drawText("/\\ SKIP +$5", bx + bw / 2, by + 143, kColWhite, FontSize::Tiny, true);
            }
        } else {
            assets_.drawText("UPCOMING", bx + bw / 2, by + 124, kColMuted, FontSize::Tiny, true);
        }
    }

    drawPanel(128, 248, 344, 20, {22, 28, 34, 230}, kColBorder);
    assets_.drawText("[X] Play Blind   |   [/\\] Skip (+$5)   |   START: Main Menu",
                     300, 252, kColWhite, FontSize::Tiny, true);
}

void GameRenderer::drawBackground(float time) {
    SDL_SetRenderDrawColor(r_, 24, 84, 62, 255);
    SDL_RenderClear(r_);

    const int offset = static_cast<int>(std::fmod(time * 12.0f, 32.0f));
    SDL_SetRenderDrawColor(r_, 29, 94, 70, 110);
    for (int x = -32 + offset; x < kScreenWidth + 32; x += 32) {
        SDL_Rect band{x, 0, 12, kScreenHeight};
        SDL_RenderFillRect(r_, &band);
    }

    SDL_Rect frame{124, 4, kScreenWidth - 128, kScreenHeight - 8};
    SDL_SetRenderDrawColor(r_, 14, 52, 38, 160);
    SDL_RenderDrawRect(r_, &frame);
}

void GameRenderer::drawCard(const Card& card, int x, int y, bool focused, bool dimmed, bool glow) {
    SDL_Rect shadow{x + 2, y + 3, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, dimmed ? 55 : 105);
    SDL_RenderFillRect(r_, &shadow);

    SDL_Texture* enh = assets_.enhancers();
    SDL_Texture* deck = assets_.deck();
    const Uint8 mod = dimmed ? 155 : 255;

    SDL_Rect dst{x, y, kCardW, kCardH};
    if (enh) {
        int baseCol = 1, baseRow = 0;
        if (card.enhancement == Enhancement::Bonus)      { baseCol = 1; baseRow = 1; }
        else if (card.enhancement == Enhancement::Mult)  { baseCol = 2; baseRow = 1; }
        else if (card.enhancement == Enhancement::Wild)  { baseCol = 3; baseRow = 1; }
        else if (card.enhancement == Enhancement::Glass) { baseCol = 5; baseRow = 1; }
        else if (card.enhancement == Enhancement::Stone) { baseCol = 5; baseRow = 0; }

        SDL_SetTextureColorMod(enh, mod, mod, mod);
        SDL_Rect baseSrc{baseCol * kCardW, baseRow * kCardH, kCardW, kCardH};
        SDL_RenderCopy(r_, enh, &baseSrc, &dst);
        SDL_SetTextureColorMod(enh, 255, 255, 255);
    }
    if (deck && card.enhancement != Enhancement::Stone) {
        SDL_SetTextureColorMod(deck, mod, mod, mod);
        SDL_Rect faceSrc{card.spriteCol() * kCardW, card.spriteRow() * kCardH, kCardW, kCardH};
        SDL_RenderCopy(r_, deck, &faceSrc, &dst);
        SDL_SetTextureColorMod(deck, 255, 255, 255);
    }

    if (card.debuffed) {
        SDL_SetRenderDrawColor(r_, 220, 46, 46, 230);
        SDL_RenderDrawLine(r_, x + 4, y + 4, x + kCardW - 5, y + kCardH - 5);
        SDL_RenderDrawLine(r_, x + 5, y + 4, x + kCardW - 4, y + kCardH - 5);
        SDL_RenderDrawLine(r_, x + kCardW - 5, y + 4, x + 4, y + kCardH - 5);
        SDL_RenderDrawLine(r_, x + kCardW - 4, y + 4, x + 5, y + kCardH - 5);
    }

    if (glow) {
        SDL_Rect g1{x - 1, y - 1, kCardW + 2, kCardH + 2};
        SDL_SetRenderDrawColor(r_, 110, 210, 255, 255);
        SDL_RenderDrawRect(r_, &g1);
        SDL_Rect g2{x - 2, y - 2, kCardW + 4, kCardH + 4};
        SDL_SetRenderDrawColor(r_, 255, 230, 120, 220);
        SDL_RenderDrawRect(r_, &g2);
    } else if (focused) {
        SDL_Rect hl{x - 1, y - 1, kCardW + 2, kCardH + 2};
        SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
        SDL_RenderDrawRect(r_, &hl);
        SDL_Rect hl2{x - 2, y - 2, kCardW + 4, kCardH + 4};
        SDL_RenderDrawRect(r_, &hl2);

        const int cx = x + kCardW / 2;
        const int py = y + kCardH + 5;
        for (int row = 0; row < 4; ++row) {
            SDL_RenderDrawLine(r_, cx - row, py + row, cx + row, py + row);
        }
    }
}

void GameRenderer::drawJokerSprite(JokerId id, int x, int y, bool focused, bool glow) {
    const JokerDef& def = getJokerDef(id);
    SDL_Rect shadow{x + 2, y + 3, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 105);
    SDL_RenderFillRect(r_, &shadow);

    SDL_Texture* tex = (def.spriteRow < 8) ? assets_.jokers0() : assets_.jokers1();
    if (tex) {
        SDL_Rect src{def.spriteCol * kCardW, (def.spriteRow % 8) * kCardH, kCardW, kCardH};
        SDL_Rect dst{x, y, kCardW, kCardH};
        SDL_RenderCopy(r_, tex, &src, &dst);
    }

    if (glow || focused) {
        SDL_Color c = glow ? SDL_Color{255, 110, 90, 255} : kColGold;
        SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, 255);
        SDL_Rect r1{x - 1, y - 1, kCardW + 2, kCardH + 2};
        SDL_Rect r2{x - 2, y - 2, kCardW + 4, kCardH + 4};
        SDL_RenderDrawRect(r_, &r1);
        SDL_RenderDrawRect(r_, &r2);
    }
}

void GameRenderer::drawConsumableSprite(ConsumableId id, int x, int y, bool focused) {
    const ConsumableDef& def = getConsumableDef(id);
    SDL_Rect shadow{x + 2, y + 3, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 105);
    SDL_RenderFillRect(r_, &shadow);

    if (SDL_Texture* tex = assets_.tarots()) {
        SDL_Rect src{def.spriteCol * kCardW, def.spriteRow * kCardH, kCardW, kCardH};
        SDL_Rect dst{x, y, kCardW, kCardH};
        SDL_RenderCopy(r_, tex, &src, &dst);
    }

    if (focused) {
        SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
        SDL_Rect r1{x - 1, y - 1, kCardW + 2, kCardH + 2};
        SDL_Rect r2{x - 2, y - 2, kCardW + 4, kCardH + 4};
        SDL_RenderDrawRect(r_, &r1);
        SDL_RenderDrawRect(r_, &r2);
    }
}

void GameRenderer::drawSidebar(const GameState& game, const UIAnimator& anim) {
    drawPanel(4, 4, 116, 264, kColPanel, kColBorder);

    SDL_Color blindFill{36, 72, 108, 255};
    SDL_Color blindBorder{92, 168, 235, 255};
    if (game.phase() == GamePhase::Shop) {
        blindFill = {112, 54, 96, 255};
        blindBorder = {235, 134, 206, 255};
    } else if (game.phase() == GamePhase::BlindSelect) {
        blindFill = {42, 86, 68, 255};
        blindBorder = {112, 206, 156, 255};
    } else if (game.blindType() == BlindType::Big) {
        blindFill = {124, 72, 26, 255};
        blindBorder = {240, 164, 56, 255};
    } else if (game.blindType() == BlindType::Boss) {
        blindFill = {112, 34, 58, 255};
        blindBorder = {235, 92, 128, 255};
    }

    drawPanel(8, 8, 108, 52, blindFill, blindBorder);
    if (game.phase() == GamePhase::Shop) {
        assets_.drawText("BALATRO SHOP", 62, 12, kColGold, FontSize::Small, true);
        assets_.drawText("Upgrade your run!", 62, 30, kColWhite, FontSize::Tiny, true);
        assets_.drawText(getDeckDef(game.deckType()).name, 62, 44, kColMuted, FontSize::Tiny, true);
    } else if (game.phase() == GamePhase::BlindSelect) {
        assets_.drawText("CHOOSE BLIND", 62, 12, kColGold, FontSize::Small, true);
        assets_.drawText(getDeckDef(game.deckType()).name, 62, 28, kColWhite, FontSize::Tiny, true);
        assets_.drawText("Ante " + std::to_string(game.ante()) + " of 8", 62, 42, kColMuted, FontSize::Tiny, true);
    } else {
        assets_.drawText(game.blindInfo().name, 62, 10, kColWhite, FontSize::Small, true);
        if (SDL_Texture* bChips = assets_.blindChips()) {
            const int idx = game.blindInfo().chipIconIndex;
            SDL_Rect src{(idx % 8) * 24, (idx / 8) * 24, 24, 24};
            SDL_Rect dst{12, 25, 24, 24};
            SDL_RenderCopy(r_, bChips, &src, &dst);
        }
        assets_.drawText("Score at least", 40, 24, {225, 232, 238, 255}, FontSize::Tiny, false);
        assets_.drawText(std::to_string(game.blindInfo().targetScore), 40, 36, kColGold, FontSize::Medium, false);
    }

    drawPanel(8, 64, 108, 38, kColSubPanel, kColBorder);
    assets_.drawText("Round score", 62, 66, kColMuted, FontSize::Tiny, true);
    const int64_t shownScore = anim.isScoring() ? anim.displayedRoundScore() : game.roundScore();
    assets_.drawText(std::to_string(shownScore), 62, 76, kColWhite, FontSize::Medium, true);

    const int barX = 14, barY = 95, barW = 96, barH = 4;
    SDL_Rect barBg{barX, barY, barW, barH};
    SDL_SetRenderDrawColor(r_, 42, 48, 56, 255);
    SDL_RenderFillRect(r_, &barBg);
    if (game.blindInfo().targetScore > 0) {
        float ratio = static_cast<float>(shownScore) / static_cast<float>(game.blindInfo().targetScore);
        ratio = std::clamp(ratio, 0.0f, 1.0f);
        SDL_Rect barFg{barX, barY, static_cast<int>(barW * ratio), barH};
        SDL_SetRenderDrawColor(r_, ratio >= 1.0f ? 255 : 86, ratio >= 1.0f ? 206 : 196, ratio >= 1.0f ? 72 : 120, 255);
        SDL_RenderFillRect(r_, &barFg);
    }

    drawPanel(8, 106, 108, 60, kColSubPanel, kColBorder);
    std::string handName;
    int handLvl = 1;
    int64_t chipsVal = 0;
    int64_t multVal = 0;

    if (anim.isScoring()) {
        handName = anim.activeBreakdown().eval.displayName;
        handLvl = anim.activeBreakdown().handLevel;
        chipsVal = anim.displayedChips();
        multVal = anim.displayedMult();
    } else if (game.phase() == GamePhase::Playing) {
        ScoreBreakdown preview = game.previewSelectedScore();
        if (preview.eval.type != HandType::None) {
            handName = preview.eval.displayName;
            handLvl = preview.handLevel;
            chipsVal = preview.baseChips;
            multVal = preview.baseMult;
        }
    }

    if (!handName.empty()) {
        assets_.drawText(handName, 62, 109, kColWhite, FontSize::Small, true);
        assets_.drawText("lvl." + std::to_string(handLvl), 62, 121, kColGold, FontSize::Tiny, true);
    } else {
        const char* idleText = (game.phase() == GamePhase::Shop) ? "Shop Open"
                             : (game.phase() == GamePhase::BlindSelect) ? "Choose Blind"
                             : "Select cards";
        assets_.drawText(idleText, 62, 114, kColMuted, FontSize::Small, true);
    }

    const int cPop = static_cast<int>(anim.chipsPulse() * 3.0f);
    const int mPop = static_cast<int>(anim.multPulse() * 3.0f);
    drawPanel(12 - cPop, 134 - cPop, 44 + cPop * 2, 24 + cPop * 2, {28, 106, 212, 255}, {126, 194, 255, 255});
    drawPanel(68 - mPop, 134 - mPop, 44 + mPop * 2, 24 + mPop * 2, {206, 52, 46, 255}, {255, 136, 128, 255});
    assets_.drawText(std::to_string(chipsVal), 34, 138 - cPop / 2, kColWhite, FontSize::Medium, true);
    assets_.drawText("X", 62, 138, kColRed, FontSize::Medium, true);
    assets_.drawText(std::to_string(multVal), 90, 138 - mPop / 2, kColWhite, FontSize::Medium, true);

    drawPanel(8, 170, 52, 34, kColSubPanel, kColBorder);
    assets_.drawText("Hands", 34, 172, kColMuted, FontSize::Tiny, true);
    assets_.drawText(std::to_string(game.handsLeft()), 34, 184, kColBlue, FontSize::Medium, true);

    drawPanel(64, 170, 52, 34, kColSubPanel, kColBorder);
    assets_.drawText("Discards", 90, 172, kColMuted, FontSize::Tiny, true);
    assets_.drawText(std::to_string(game.discardsLeft()), 90, 184, kColRed, FontSize::Medium, true);

    drawPanel(8, 208, 108, 26, kColSubPanel, {214, 168, 52, 255});
    assets_.drawText("$" + std::to_string(game.money()), 62, 213, kColGold, FontSize::Medium, true);

    drawPanel(8, 238, 52, 26, kColSubPanel, kColBorder);
    assets_.drawText("Ante", 34, 240, kColMuted, FontSize::Tiny, true);
    assets_.drawText(std::to_string(game.ante()) + "/8", 34, 250, kColGold, FontSize::Small, true);

    drawPanel(64, 238, 52, 26, kColSubPanel, kColBorder);
    assets_.drawText("Round", 90, 240, kColMuted, FontSize::Tiny, true);
    assets_.drawText(std::to_string(game.roundNumber()), 90, 250, kColWhite, FontSize::Small, true);
}

void GameRenderer::drawJokerAndConsumableTrays(const GameState& game, const UIAnimator& anim,
                                               FocusZone focusZone, int cursorIdx) {
    const SDL_Color jBorder = (focusZone == FocusZone::Jokers) ? kColGold : SDL_Color{46, 114, 84, 255};
    drawPanel(128, 8, 234, 58, {16, 56, 40, 210}, jBorder);
    for (int i = 0; i < GameState::kMaxJokers; ++i) {
        const int sx = 136 + i * 44;
        const int sy = 11;
        drawPanel(sx, sy, kCardW, kCardH, {12, 42, 30, 170}, {38, 92, 68, 190});
        if (i < static_cast<int>(game.jokers().size())) {
            const float jp = anim.jokerPop(i);
            const int lift = static_cast<int>(jp * 7.0f);
            const bool focused = (focusZone == FocusZone::Jokers && i == cursorIdx && !anim.isScoring());
            drawJokerSprite(game.jokers()[i].id, sx, sy - lift, focused, jp > 0.15f);
        }
    }
    assets_.drawText("JOKERS " + std::to_string(game.jokers().size()) + "/5",
                     245, 57, {150, 206, 176, 255}, FontSize::Tiny, true, false);

    const SDL_Color cBorder = (focusZone == FocusZone::Consumables) ? kColGold : SDL_Color{46, 114, 84, 255};
    drawPanel(368, 8, 104, 58, {16, 56, 40, 210}, cBorder);
    for (int i = 0; i < GameState::kMaxConsumables; ++i) {
        const int sx = 379 + i * 44;
        const int sy = 11;
        drawPanel(sx, sy, kCardW, kCardH, {12, 42, 30, 170}, {38, 92, 68, 190});
        if (i < static_cast<int>(game.consumables().size())) {
            const bool focused = (focusZone == FocusZone::Consumables && i == cursorIdx && !anim.isScoring());
            drawConsumableSprite(game.consumables()[i], sx, sy, focused);
        }
    }
    assets_.drawText("ITEMS " + std::to_string(game.consumables().size()) + "/2",
                     420, 57, {150, 206, 176, 255}, FontSize::Tiny, true, false);
}

void GameRenderer::drawScoringArea(const UIAnimator& anim) {
    if (!anim.isScoring()) return;

    const auto& cards = anim.scoringCards();
    const auto& visuals = anim.scoringVisuals();
    for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
        const CardVisual& sv = visuals[i];
        const bool scores = anim.isScoringCard(i);
        const bool isActive = (i == anim.activeScoringCardIdx());
        const int popLift = static_cast<int>(sv.pop * 12.0f);
        drawCard(cards[i], static_cast<int>(sv.x), static_cast<int>(sv.y) - popLift,
                 false, !scores, isActive || sv.pop > 0.25f);
    }

    for (const auto& p : anim.popups()) {
        SDL_Color bg = p.isMult ? SDL_Color{206, 52, 46, 235} : SDL_Color{28, 106, 212, 235};
        SDL_Color bd = p.isMult ? SDL_Color{255, 150, 140, 255} : SDL_Color{140, 206, 255, 255};
        const int pw = 30;
        const int ph = 14;
        drawPanel(static_cast<int>(p.x) - pw / 2, static_cast<int>(p.y) - ph / 2, pw, ph, bg, bd);
        assets_.drawText(p.text, static_cast<int>(p.x), static_cast<int>(p.y) - 6, kColWhite, FontSize::Small, true);
    }

    if (anim.totalBannerAlpha() > 0.05f) {
        const auto& sb = anim.activeBreakdown();
        drawPanel(216, 70, 168, 22, {22, 28, 36, 235}, kColGold);
        assets_.drawText("+" + std::to_string(sb.totalScore), 300, 72, kColGold, FontSize::Medium, true);
    }
}

void GameRenderer::drawHandArea(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx) {
    const SDL_Color hBorder = (focusZone == FocusZone::Hand) ? SDL_Color{76, 156, 114, 220} : SDL_Color{42, 106, 78, 180};
    drawPanel(128, 166, 296, 76, {16, 56, 40, 140}, hBorder);

    const auto& hand = game.hand();
    const bool showFocus = (game.phase() == GamePhase::Playing && focusZone == FocusZone::Hand && !anim.isScoring());

    for (int i = 0; i < static_cast<int>(hand.size()); ++i) {
        const Card& c = hand[i];
        const CardVisual* v = anim.getHandVisual(c.id);
        int cx = v ? static_cast<int>(v->x) : (136 + i * 36);
        int cy = v ? static_cast<int>(v->y) : 186;
        drawCard(c, cx, cy, showFocus && i == cursorIdx, false, false);
    }

    if (game.phase() == GamePhase::Playing && !anim.isScoring() && game.selectedCount() > 0) {
        assets_.drawText("Selected: " + std::to_string(game.selectedCount()) + "/5",
                         276, 152, kColGold, FontSize::Tiny, true);
    }
}

void GameRenderer::drawDeckPile(const GameState& game) {
    SDL_Texture* enh = assets_.enhancers();
    const DeckDef& deckDef = getDeckDef(game.deckType());
    const int dx = 434;
    const int dy = 180;
    const int stackLayers = game.drawPile().empty() ? 0 : (game.drawPile().size() > 20 ? 3 : 2);
    for (int i = stackLayers - 1; i >= 0; --i) {
        if (enh) {
            SDL_Rect backSrc{deckDef.spriteCol * kCardW, deckDef.spriteRow * kCardH, kCardW, kCardH};
            SDL_Rect backDst{dx + i * 2, dy - i * 2, kCardW, kCardH};
            SDL_RenderCopy(r_, enh, &backSrc, &backDst);
        }
    }
    drawPanel(430, 231, 44, 13, {20, 26, 32, 230}, kColBorder);
    assets_.drawText(std::to_string(game.drawPile().size()) + "/" + std::to_string(game.fullDeck().size()),
                     452, 232, kColWhite, FontSize::Tiny, true, false);
}

void GameRenderer::drawShopView(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx) {
    drawPanel(128, 72, 344, 170, {24, 30, 38, 240}, {214, 140, 56, 255});

    if (SDL_Texture* sign = assets_.shopSign()) {
        const int frame = static_cast<int>(anim.time() * 4.0f) % 4;
        SDL_Rect src{frame * 64, 0, 64, 32};
        SDL_Rect dst{136, 78, 64, 32};
        SDL_RenderCopy(r_, sign, &src, &dst);
    }
    assets_.drawText("BUY JOKERS, PLANETS & TAROTS", 336, 86, kColGold, FontSize::Small, true);

    const auto& offers = game.shopOffers();
    for (int i = 0; i < static_cast<int>(offers.size()); ++i) {
        const ShopOffer& offer = offers[i];
        const int sx = 152 + i * 78;
        const int sy = 120;
        const bool focused = (focusZone == FocusZone::Shop && i == cursorIdx);

        if (offer.sold) {
            drawPanel(sx, sy - 15, kCardW, 13, {36, 40, 46, 220}, kColBorder);
            assets_.drawText("SOLD", sx + kCardW / 2, sy - 14, kColMuted, FontSize::Tiny, true, false);
            drawPanel(sx, sy, kCardW, kCardH, {18, 22, 28, 180}, {46, 54, 62, 180});
        } else {
            const bool canAfford = (game.money() >= offer.price);
            drawPanel(sx, sy - 15, kCardW, 13,
                      canAfford ? SDL_Color{34, 78, 44, 240} : SDL_Color{82, 30, 32, 240},
                      canAfford ? kColGold : kColRed);
            assets_.drawText("$" + std::to_string(offer.price), sx + kCardW / 2, sy - 14,
                             canAfford ? kColGold : kColRed, FontSize::Tiny, true, false);

            if (offer.type == ShopOffer::Type::Joker) {
                drawJokerSprite(offer.jokerId, sx, sy, focused, false);
            } else {
                drawConsumableSprite(offer.consumableId, sx, sy, focused);
            }
        }
    }

    drawTooltipBar(game, focusZone, cursorIdx);
}

void GameRenderer::drawTooltipBar(const GameState& game, FocusZone focusZone, int cursorIdx) {
    std::string title;
    std::string desc;

    if (focusZone == FocusZone::Shop && cursorIdx >= 0 && cursorIdx < static_cast<int>(game.shopOffers().size())) {
        const ShopOffer& offer = game.shopOffers()[cursorIdx];
        if (offer.sold) {
            title = "Sold Out";
            desc = "Press /\\ to Reroll ($" + std::to_string(game.rerollCost()) + ") or [] for Next Blind";
        } else if (offer.type == ShopOffer::Type::Joker) {
            const auto& d = getJokerDef(offer.jokerId);
            title = std::string("[Joker] ") + d.name + " ($" + std::to_string(offer.price) + ")";
            desc = d.description;
        } else {
            const auto& d = getConsumableDef(offer.consumableId);
            title = std::string(d.kind == ConsumableKind::Planet ? "[Planet] " : "[Tarot] ") +
                    d.name + " ($" + std::to_string(offer.price) + ")";
            desc = d.description;
        }
    } else if (focusZone == FocusZone::Jokers && cursorIdx >= 0 && cursorIdx < static_cast<int>(game.jokers().size())) {
        const auto& j = game.jokers()[cursorIdx];
        title = std::string(j.def().name) + " (L/R: Move | /\\: Sell +$" + std::to_string(j.sellValue()) + ")";
        desc = j.def().description;
    } else if (focusZone == FocusZone::Consumables && cursorIdx >= 0 && cursorIdx < static_cast<int>(game.consumables().size())) {
        const auto& d = getConsumableDef(game.consumables()[cursorIdx]);
        title = std::string(d.name) + " (X: Use | /\\: Sell +$1)";
        desc = d.description;
    } else if (!game.lastMessage().empty()) {
        title = game.lastMessage();
    }

    if (title.empty()) return;

    const int ty = (game.phase() == GamePhase::Shop) ? 186 : 112;
    drawPanel(136, ty, 328, 38, {18, 22, 28, 238}, kColGold);
    assets_.drawText(title, 300, ty + 4, kColGold, FontSize::Small, true);
    if (!desc.empty()) {
        assets_.drawText(desc, 300, ty + 20, kColWhite, FontSize::Tiny, true);
    }
}

void GameRenderer::drawActionBar(const GameState& game, const UIAnimator& anim, FocusZone focusZone) {
    const bool busy = anim.isScoring();

    if (game.phase() == GamePhase::Shop) {
        drawPanel(128, 248, 88, 20, {30, 108, 210, 255}, {126, 194, 255, 255});
        assets_.drawText("[ ] NEXT BLIND", 172, 252, kColWhite, FontSize::Tiny, true);

        const bool canReroll = (game.money() >= game.rerollCost());
        drawPanel(220, 248, 96, 20,
                  canReroll ? SDL_Color{46, 134, 72, 255} : SDL_Color{38, 44, 52, 210},
                  canReroll ? kColGreen : kColBorder);
        assets_.drawText(focusZone == FocusZone::Shop
                             ? ("/\\ REROLL $" + std::to_string(game.rerollCost()))
                             : "/\\ SELL ITEM",
                         268, 252, canReroll || focusZone != FocusZone::Shop ? kColWhite : kColMuted, FontSize::Tiny, true);

        drawPanel(320, 248, 74, 20, {184, 128, 34, 255}, kColGold);
        assets_.drawText(focusZone == FocusZone::Shop ? "X:BUY" : "X:USE", 357, 252, kColWhite, FontSize::Tiny, true);

        drawPanel(398, 248, 74, 20, {28, 34, 42, 220}, kColBorder);
        assets_.drawText("UP/DN:TRAY", 435, 252, kColWhite, FontSize::Tiny, true);
        return;
    }

    const bool playOk = game.canPlay() && !busy;
    const bool discOk = game.canDiscard() && !busy;

    drawPanel(128, 248, 80, 20,
              playOk ? SDL_Color{30, 108, 210, 255} : SDL_Color{38, 44, 52, 210},
              playOk ? SDL_Color{126, 194, 255, 255} : kColBorder);
    assets_.drawText("[ ] PLAY", 168, 252, playOk ? kColWhite : kColMuted, FontSize::Small, true);

    drawPanel(212, 248, 80, 20,
              discOk ? SDL_Color{202, 52, 46, 255} : SDL_Color{38, 44, 52, 210},
              discOk ? SDL_Color{255, 138, 130, 255} : kColBorder);
    assets_.drawText("/\\ DISC", 252, 252, discOk ? kColWhite : kColMuted, FontSize::Small, true);

    const bool byRank = (game.sortMode() == SortMode::ByRank);
    drawPanel(296, 248, 54, 20,
              byRank ? SDL_Color{184, 128, 34, 255} : SDL_Color{34, 42, 50, 220},
              byRank ? kColGold : kColBorder);
    assets_.drawText("L:RANK", 323, 252, kColWhite, FontSize::Tiny, true);

    drawPanel(354, 248, 54, 20,
              !byRank ? SDL_Color{184, 128, 34, 255} : SDL_Color{34, 42, 50, 220},
              !byRank ? kColGold : kColBorder);
    assets_.drawText("R:SUIT", 381, 252, kColWhite, FontSize::Tiny, true);

    drawPanel(412, 248, 60, 20, {28, 34, 42, 220}, kColBorder);
    assets_.drawText("UP:ITEMS", 442, 252, kColWhite, FontSize::Tiny, true);
}

void GameRenderer::drawModals(const GameState& game, const UIAnimator& anim) {
    if (anim.isScoring()) return;

    if (game.phase() == GamePhase::RoundWon) {
        drawPanel(144, 82, 312, 98, {24, 34, 44, 248}, kColGold);
        assets_.drawText("BLIND DEFEATED!", 300, 90, kColGold, FontSize::Large, true);
        assets_.drawText("Blind Reward: $" + std::to_string(game.blindInfo().rewardMoney) +
                         "  |  Hands Left: " + std::to_string(game.handsLeft()),
                         300, 118, kColWhite, FontSize::Tiny, true);
        assets_.drawText("Cash Out: +$" + std::to_string(game.lastRoundPayout()),
                         300, 134, kColGold, FontSize::Medium, true);
        drawPanel(204, 156, 192, 18, {30, 114, 212, 255}, {126, 194, 255, 255});
        assets_.drawText("Press [X] to Enter Shop", 300, 159, kColWhite, FontSize::Small, true);
    } else if (game.phase() == GamePhase::GameOver) {
        drawPanel(144, 82, 312, 96, {44, 20, 24, 248}, kColRed);
        assets_.drawText("GAME OVER", 300, 92, kColRed, FontSize::Large, true);
        assets_.drawText("Reached Ante " + std::to_string(game.ante()) + " - " + game.blindInfo().name,
                         300, 122, kColWhite, FontSize::Small, true);
        drawPanel(164, 150, 130, 18, {196, 52, 46, 255}, {255, 140, 132, 255});
        assets_.drawText("[X] New Run", 229, 153, kColWhite, FontSize::Tiny, true);
        drawPanel(306, 150, 130, 18, {46, 56, 68, 255}, kColBorder);
        assets_.drawText("[O] Main Menu", 371, 153, kColWhite, FontSize::Tiny, true);
    }
}

void GameRenderer::render(const GameState& game, const UIAnimator& anim,
                          FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby) {
    if (game.phase() == GamePhase::MainMenu) {
        drawMainMenu(anim, lobby);
        return;
    }
    if (game.phase() == GamePhase::DeckSelect) {
        drawDeckSelect(anim, lobby);
        return;
    }
    if (game.phase() == GamePhase::Collection) {
        drawCollection(anim, lobby);
        return;
    }
    if (game.phase() == GamePhase::BlindSelect) {
        drawBlindSelect(game, anim);
        return;
    }

    drawBackground(anim.time());
    drawSidebar(game, anim);
    drawJokerAndConsumableTrays(game, anim, focusZone, cursorIdx);

    if (game.phase() == GamePhase::Shop) {
        drawShopView(game, anim, focusZone, cursorIdx);
    } else {
        drawScoringArea(anim);
        drawHandArea(game, anim, focusZone, cursorIdx);
        drawDeckPile(game);
        if (!anim.isScoring() && game.phase() == GamePhase::Playing &&
            (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables)) {
            drawTooltipBar(game, focusZone, cursorIdx);
        }
    }

    drawActionBar(game, anim, focusZone);
    drawModals(game, anim);
}

} // namespace balatro::ui
