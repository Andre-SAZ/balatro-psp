#include "renderer.hpp"
#include "../core/localization.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace balatro::ui {

namespace {
const char* locJokerName(JokerId id) { return trIdx("joker", static_cast<int>(id), "name", getJokerDef(id).name); }
const char* locJokerDesc(JokerId id) { return trIdx("joker", static_cast<int>(id), "desc", getJokerDef(id).description); }
const char* locConsName(ConsumableId id) { return trIdx("cons", static_cast<int>(id), "name", getConsumableDef(id).name); }
const char* locConsDesc(ConsumableId id) { return trIdx("cons", static_cast<int>(id), "desc", getConsumableDef(id).description); }
const char* locVoucherName(VoucherId id) { return trIdx("voucher", static_cast<int>(id), "name", getVoucherDef(id).name); }
const char* locVoucherDesc(VoucherId id) { return trIdx("voucher", static_cast<int>(id), "desc", getVoucherDef(id).description); }
const char* locDeckName(DeckType id) { return trIdx("deck", static_cast<int>(id), "name", getDeckDef(id).name); }
const char* locDeckDesc(DeckType id) { return trIdx("deck", static_cast<int>(id), "desc", getDeckDef(id).description); }
const char* locStakeName(StakeId id) { return trIdx("stake", static_cast<int>(id), "name", getStakeDef(id).name); }
const char* locStakeDesc(StakeId id) { return trIdx("stake", static_cast<int>(id), "desc", getStakeDef(id).description); }
const char* locChalName(ChallengeId id) { return trIdx("chal", static_cast<int>(id), "name", getChallengeDef(id).name); }
const char* locChalDesc(ChallengeId id) { return trIdx("chal", static_cast<int>(id), "desc", getChallengeDef(id).description); }
const char* locTagName(SkipTagId id) { return trIdx("tag", static_cast<int>(id), "name", getSkipTagDef(id).name); }
const char* locPackName(BoosterPackType id) { return trIdx("pack", static_cast<int>(id), "name", getBoosterPackDef(id).name); }
const char* locPackDesc(BoosterPackType id) { return trIdx("pack", static_cast<int>(id), "desc", getBoosterPackDef(id).description); }
const char* locHandName(HandType id) { return trIdx("hand", static_cast<int>(id), "name", handTypeName(id)); }
const char* locBlindName(const BlindInfo& bi) {
    if (bi.bossEffect != BossEffect::None) {
        return trIdx("boss", static_cast<int>(bi.bossEffect), "name", bi.name);
    }
    if (bi.type == BlindType::Small) return tr("ui.small_blind", bi.name);
    if (bi.type == BlindType::Big) return tr("ui.big_blind", bi.name);
    return bi.name;
}
const char* locBlindDesc(const BlindInfo& bi) {
    if (bi.bossEffect != BossEffect::None) {
        return trIdx("boss", static_cast<int>(bi.bossEffect), "desc", bi.description);
    }
    return bi.description;
}

const SDL_Color kColWhite{245, 245, 240, 255};
const SDL_Color kColMuted{172, 186, 194, 255};
const SDL_Color kColGold{255, 206, 72, 255};
const SDL_Color kColBlue{86, 178, 255, 255};
const SDL_Color kColRed{255, 92, 84, 255};
const SDL_Color kColGreen{96, 218, 134, 255};
const SDL_Color kColPanel{28, 34, 42, 245};
const SDL_Color kColSubPanel{20, 24, 30, 255};
const SDL_Color kColBorder{72, 84, 98, 255};

const char* editionTag(Edition ed) {
    switch (ed) {
        case Edition::Foil:        return " [Foil]";
        case Edition::Holographic: return " [Holo]";
        case Edition::Polychrome:  return " [Poly]";
        case Edition::Negative:    return " [Neg]";
        default:                   return "";
    }
}

std::string formatCompactNum(int64_t val) {
    const bool neg = val < 0;
    const double absV = std::abs(static_cast<double>(val));
    char buf[32];
    if (absV < 100000.0) {
        std::snprintf(buf, sizeof(buf), "%lld", static_cast<long long>(val));
        return buf;
    }
    if (absV < 1e6) {
        std::snprintf(buf, sizeof(buf), "%s%.1fK", neg ? "-" : "", absV / 1e3);
        return buf;
    }
    if (absV < 1e9) {
        std::snprintf(buf, sizeof(buf), "%s%.2fM", neg ? "-" : "", absV / 1e6);
        return buf;
    }
    if (absV < 1e12) {
        std::snprintf(buf, sizeof(buf), "%s%.2fB", neg ? "-" : "", absV / 1e9);
        return buf;
    }
    std::snprintf(buf, sizeof(buf), "%s%.2e", neg ? "-" : "", absV);
    return buf;
}

std::string formatJokerScaling(const JokerInstance& j, const GameState* game = nullptr) {
    static constexpr const char* kSuitNames[4] = {"Hearts", "Clubs", "Diamonds", "Spades"};
    static constexpr const char* kRankNames[13] = {"2", "3", "4", "5", "6", "7", "8", "9", "10", "Jack", "Queen", "King", "Ace"};

    std::string out;
    if (j.eternal) out += " [Eternal]";
    if (j.perishableRounds == 0) out += " [PERISHED]";
    else if (j.perishableRounds > 0) out += " [Perishable: " + std::to_string(j.perishableRounds) + "/5]";
    if (j.rental) out += " [Rental -$3]";
    if (j.bonusChips != 0) {
        out += " [+" + std::to_string(j.bonusChips) + " Chips]";
    }
    if (j.bonusMult != 0) {
        out += " [+" + std::to_string(j.bonusMult) + " Mult]";
    }
    if (j.xMultHundredths != 100) {
        const int whole = j.xMultHundredths / 100;
        const int frac = std::abs(j.xMultHundredths % 100);
        out += " [X" + std::to_string(whole) + "." + (frac < 10 ? "0" : "") + std::to_string(frac) + "]";
    }

    switch (j.id) {
        case JokerId::J_Ancient:
        case JokerId::J_Castle: {
            const int s = (j.targetSuitOrRank >= 0 && j.targetSuitOrRank < 4) ? j.targetSuitOrRank : 0;
            out += std::string(" [Suit: ") + kSuitNames[s] + "]";
            break;
        }
        case JokerId::J_Mail: {
            const int r = (j.targetSuitOrRank >= 0 && j.targetSuitOrRank < 13) ? j.targetSuitOrRank : 0;
            out += std::string(" [Rank: ") + kRankNames[r] + "]";
            break;
        }
        case JokerId::J_TodoList: {
            const auto ht = static_cast<HandType>(
                (j.targetSuitOrRank >= static_cast<int>(HandType::HighCard) &&
                 j.targetSuitOrRank <= static_cast<int>(HandType::StraightFlush))
                    ? j.targetSuitOrRank
                    : static_cast<int>(HandType::Pair));
            out += std::string(" [Hand: ") + handTypeName(ht) + "]";
            break;
        }
        case JokerId::J_Idol: {
            const int code = (j.targetSuitOrRank >= 0 && j.targetSuitOrRank < 52) ? j.targetSuitOrRank : 0;
            out += std::string(" [Card: ") + kRankNames[code % 13] + " of " + kSuitNames[code / 13] + "]";
            break;
        }
        case JokerId::J_LoyaltyCard:
            out += (j.counter <= 0) ? " [READY: X4 Mult!]" : (" [" + std::to_string(j.counter) + " hands left]");
            break;
        case JokerId::J_Yorick:
            out += " [" + std::to_string(std::max<int32_t>(0, j.counter)) + " discards left]";
            break;
        case JokerId::J_Selzer:
            out += " [" + std::to_string(std::max<int32_t>(0, j.counter)) + " hands left]";
            break;
        case JokerId::J_TurtleBean:
            out += " [+" + std::to_string(std::max<int32_t>(0, j.counter)) + " hand size]";
            break;
        case JokerId::J_Rocket:
            out += " [$" + std::to_string(std::max<int32_t>(1, j.counter)) + "/round]";
            break;
        case JokerId::J_Invisible:
            out += (j.counter >= 2) ? " [READY!]" : (" [" + std::to_string(std::max<int32_t>(0, j.counter)) + "/2 rounds]");
            break;
        default:
            break;
    }

    if (game) {
        switch (j.id) {
            case JokerId::AbstractJoker:
                out += " [+" + std::to_string(static_cast<int>(game->jokers().size()) * 3) + " Mult]";
                break;
            case JokerId::J_BlueJoker:
                out += " [+" + std::to_string(static_cast<int>(game->drawPile().size()) * 2) + " Chips]";
                break;
            case JokerId::J_Bull:
                out += " [+" + std::to_string(std::max(0, game->money()) * 2) + " Chips]";
                break;
            case JokerId::J_Bootstraps:
                out += " [+" + std::to_string((std::max(0, game->money()) / 5) * 2) + " Mult]";
                break;
            case JokerId::J_Erosion: {
                const int diff = std::max(0, 52 - static_cast<int>(game->fullDeck().size()));
                out += " [+" + std::to_string(diff * 4) + " Mult]";
                break;
            }
            case JokerId::J_Swashbuckler: {
                int sum = 0;
                for (const auto& jj : game->jokers()) sum += jj.sellValue();
                sum = std::max(0, sum - j.sellValue());
                out += " [+" + std::to_string(sum) + " Mult]";
                break;
            }
            case JokerId::J_Cloud9: {
                int nines = 0;
                for (const Card& c : game->fullDeck()) {
                    if (c.enhancement != Enhancement::Stone && c.rank == Rank::Nine) ++nines;
                }
                out += " [$" + std::to_string(nines) + "/round]";
                break;
            }
            case JokerId::J_SteelJoker: {
                int steels = 0;
                for (const Card& c : game->fullDeck()) if (c.enhancement == Enhancement::Steel) ++steels;
                const int xm = 100 + steels * 20;
                out += " [X" + std::to_string(xm / 100) + "." + std::to_string((xm % 100) / 10) + "]";
                break;
            }
            case JokerId::J_Stone: {
                int stones = 0;
                for (const Card& c : game->fullDeck()) if (c.enhancement == Enhancement::Stone) ++stones;
                out += " [+" + std::to_string(stones * 25) + " Chips]";
                break;
            }
            case JokerId::J_DriversLicense: {
                int enh = 0;
                for (const Card& c : game->fullDeck()) if (c.enhancement != Enhancement::None) ++enh;
                out += " [" + std::to_string(enh) + "/16 Enhanced]";
                break;
            }
            default:
                break;
        }
    }
    return out;
}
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

namespace {
struct RarityStyle {
    const char* label;
    SDL_Color fill;
    SDL_Color border;
    int width;
};

RarityStyle getRarityStyle(uint8_t rarity) {
    switch (rarity) {
        case 2:  return {tr("ui.rarity_uncommon", "Uncommon"),   {32, 146, 82, 245},  {84, 228, 146, 255}, 52};
        case 3:  return {tr("ui.rarity_rare", "Rare"),           {200, 46, 46, 245},  {255, 104, 98, 255}, 32};
        case 4:  return {tr("ui.rarity_legendary", "Legendary"), {142, 54, 204, 245}, {214, 130, 255, 255}, 54};
        default: return {tr("ui.rarity_common", "Common"),       {26, 112, 218, 245}, {88, 184, 255, 255}, 42};
    }
}
} // namespace

void GameRenderer::drawRarityBadge(uint8_t rarity, int x, int y, bool centered) {
    const RarityStyle st = getRarityStyle(rarity);
    const int bx = centered ? (x - st.width / 2) : x;
    drawPanel(bx, y, st.width, 11, st.fill, st.border);
    assets_.drawText(st.label, bx + st.width / 2, y + 1, kColWhite, FontSize::Micro, true, false);
}

void GameRenderer::drawButtonIcon(BtnIcon icon, int x, int y, int size) {
    if (SDL_Texture* tex = assets_.buttons()) {
        // Render 1:1 native 14x14 pixel-art centered in the requested box (zero scaling distortion)
        constexpr int kBtnNative = 14;
        SDL_Rect src{static_cast<int>(icon) * kBtnNative, 0, kBtnNative, kBtnNative};
        SDL_Rect dst{x + (size - kBtnNative) / 2, y + (size - kBtnNative) / 2, kBtnNative, kBtnNative};
        SDL_RenderCopy(r_, tex, &src, &dst);
    }
}

void GameRenderer::drawIconButton(int x, int y, int w, int h, SDL_Color fill, SDL_Color border,
                                  BtnIcon icon, const std::string& label, SDL_Color textCol,
                                  FontSize size) {
    drawPanel(x, y, w, h, fill, border);
    const int iconSz = 14;
    const int ix = x + 5;
    const int iy = y + (h - iconSz) / 2;
    drawButtonIcon(icon, ix, iy, iconSz);
    const int textCenterX = x + iconSz + 5 + (w - iconSz - 7) / 2;
    const int textY = y + (size == FontSize::Small ? (h - 12) / 2 : (h - 10) / 2);
    assets_.drawText(label, textCenterX, textY, textCol, size, true);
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
    const int logoBob = static_cast<int>(std::sin(t * 2.1f) * 3.5f);
    const int aceBob = static_cast<int>(std::sin(t * 2.5f + 0.8f) * 2.5f);

    // Top-right version badge (authentic Balatro style)
    assets_.drawText("v1.4-PSP", kScreenWidth - 34, 8, {230, 232, 236, 220}, FontSize::Tiny, true);

    // Balatro Logo centered large + Ace of Spades right in the center of the "A"
    if (SDL_Texture* logo = assets_.logo()) {
        const int lw = 210;
        const int lh = 136;
        SDL_Rect dst{(kScreenWidth - lw) / 2, 20 + logoBob, lw, lh};
        SDL_RenderCopy(r_, logo, nullptr, &dst);
    } else {
        assets_.drawText("BALATRO", kScreenWidth / 2, 58 + logoBob, kColGold, FontSize::Large, true);
    }

    // Iconic Ace of Spades centered inside the BALATRO logo
    {
        Card ace{};
        ace.rank = Rank::Ace;
        ace.suit = Suit::Spades;
        drawCard(ace, (kScreenWidth - kCardW) / 2, 62 + aceBob, false, false, false);
    }

    // Subtle compact stats pill just above the dock
    const std::string raTag = lobby.profile.areAchievementsDisabled() ? "  |  [Unlock All: No RA]" : "";
    const std::string statsLine =
        std::string(tr("ui.best_ante", "Best Ante")) + ": " + std::to_string(lobby.profile.bestAnte) +
        "  |  " + tr("ui.wins", "Wins") + ": " + std::to_string(lobby.profile.totalWins) +
        "  |  " + tr("ui.jokers", "Jokers") + ": " + std::to_string(lobby.profile.discoveredJokerCount()) + "/150" + raTag;
    assets_.drawText(statsLine, kScreenWidth / 2, 174, {236, 218, 152, 235}, FontSize::Tiny, true);

    // Bottom-left Profile P1/P2/P3 box (authentic Balatro reference; selectable at menuCursor == -1 or via Triangle)
    {
        const bool profSel = (!lobby.optionsOpen && !lobby.githubOpen && lobby.menuCursor == -1);
        const int px = 10;
        const int py = 194 - (profSel ? 3 : 0);
        drawPanel(px, py, 62, 52, {34, 42, 50, 242}, profSel ? kColGold : SDL_Color{88, 102, 116, 255});
        if (profSel) {
            SDL_Rect r2{px - 2, py - 2, 66, 56};
            SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
            SDL_RenderDrawRect(r_, &r2);
        }
        assets_.drawText(tr("ui.save", "SAVE"), 41, py + 4, profSel ? kColGold : kColWhite, FontSize::Tiny, true);
        drawPanel(17, py + 19, 48, 22,
                  profSel ? SDL_Color{128, 144, 158, 250} : SDL_Color{104, 116, 126, 240},
                  profSel ? kColGold : SDL_Color{148, 160, 170, 255});
        const std::string slotName = "P" + std::to_string(std::clamp(lobby.profileSlot, 0, 2) + 1);
        assets_.drawText(slotName, 41, py + 24, kColWhite, FontSize::Small, true);
        if (lobby.unsaved) {
            assets_.drawText("*", 62, py + 4, kColGold, FontSize::Small, true);
        }
    }

    // Center Main Dock (authentic Balatro colors: PLAY Blue, OPTIONS Orange, QUIT Red, COLLECTION Green)
    const bool hasSave = true; // LOAD always available (native Saved Data Utility)
    drawPanel(78, 192, 330, 56, {34, 42, 50, 245}, {88, 102, 116, 255});

    struct MenuBtn {
        const char* label;
        std::string sub;
        int width;
        SDL_Color fill;
        SDL_Color border;
    };

    if (hasSave) {
        const MenuBtn btns[5] = {
            {tr("ui.load", "LOAD"),       "", 60, {42, 168, 106, 255}, {126, 236, 176, 255}},
            {tr("ui.new", "NEW"),         "", 56, {24, 134, 240, 255}, {126, 202, 255, 255}},
            {tr("ui.options", "OPTIONS"), "", 72, {236, 152, 24, 255}, {255, 214, 112, 255}},
            {tr("ui.quit", "QUIT"),       "", 56, {228, 58, 58, 255},  {255, 146, 142, 255}},
            {tr("ui.coll", "COLL."),      "", 68, {52, 176, 114, 255}, {136, 236, 182, 255}},
        };
        int curX = 85;
        for (int i = 0; i < 5; ++i) {
            const bool sel = (!lobby.optionsOpen && !lobby.githubOpen && lobby.menuCursor == i);
            const int bw = btns[i].width;
            const int bh = 42;
            const int by = 199 - (sel ? 3 : 0);

            drawPanel(curX, by, bw, bh, btns[i].fill, sel ? kColGold : btns[i].border);
            if (sel) {
                SDL_Rect r2{curX - 2, by - 2, bw + 4, bh + 4};
                SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
                SDL_RenderDrawRect(r_, &r2);
            }
            if (!btns[i].sub.empty()) {
                assets_.drawText(btns[i].label, curX + bw / 2, by + 6, kColWhite, FontSize::Tiny, true);
                assets_.drawText(btns[i].sub, curX + bw / 2, by + 22, kColGold, FontSize::Tiny, true);
            } else {
                assets_.drawText(btns[i].label, curX + bw / 2, by + 14, kColWhite, FontSize::Small, true);
            }
            curX += bw + 4;
        }
    } else {
        const MenuBtn btns[4] = {
            {"PLAY",       "", 80, {24, 134, 240, 255}, {126, 202, 255, 255}},
            {"OPTIONS",    "", 72, {236, 152, 24, 255}, {255, 214, 112, 255}},
            {"QUIT",       "", 58, {228, 58, 58, 255},  {255, 146, 142, 255}},
            {"COLLECTION", "", 88, {52, 176, 114, 255}, {136, 236, 182, 255}},
        };
        int curX = 86;
        for (int i = 0; i < 4; ++i) {
            const bool sel = (!lobby.optionsOpen && !lobby.githubOpen && lobby.menuCursor == i);
            const int bw = btns[i].width;
            const int bh = 42;
            const int by = 199 - (sel ? 3 : 0);

            drawPanel(curX, by, bw, bh, btns[i].fill, sel ? kColGold : btns[i].border);
            if (sel) {
                SDL_Rect r2{curX - 2, by - 2, bw + 4, bh + 4};
                SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
                SDL_RenderDrawRect(r_, &r2);
            }
            assets_.drawText(btns[i].label, curX + bw / 2, by + (i == 0 ? 11 : 14), kColWhite,
                             (i == 0) ? FontSize::Medium : FontSize::Small, true);
            curX += bw + 5;
        }
    }

    // Bottom-right GitHub button (replaces Discord / Twitter / Language)
    {
        const int ghIdx = hasSave ? 5 : 4;
        const bool sel = (!lobby.optionsOpen && !lobby.githubOpen && lobby.menuCursor == ghIdx);
        const int gx = 414;
        const int gy = 194 - (sel ? 3 : 0);
        const int gw = 56;
        const int gh = 52;
        drawPanel(gx, gy, gw, gh, sel ? SDL_Color{54, 66, 82, 250} : SDL_Color{34, 42, 50, 242},
                  sel ? kColGold : SDL_Color{88, 102, 116, 255});
        if (sel) {
            SDL_Rect r2{gx - 2, gy - 2, gw + 4, gh + 4};
            SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
            SDL_RenderDrawRect(r_, &r2);
        }
        if (SDL_Texture* ghTex = assets_.githubIcon()) {
            SDL_Rect dst{gx + (gw - 24) / 2, gy + 7, 24, 24};
            SDL_RenderCopy(r_, ghTex, nullptr, &dst);
        }
        assets_.drawText("GitHub", gx + gw / 2, gy + 35, sel ? kColGold : kColWhite, FontSize::Tiny, true);
    }

    // Compact footer hints
    drawButtonIcon(BtnIcon::Left, 48, 253, 13);
    drawButtonIcon(BtnIcon::Right, 62, 253, 13);
    assets_.drawText("Select", 78, 255, kColWhite, FontSize::Tiny, false);
    drawButtonIcon(BtnIcon::Cross, 126, 253, 13);
    assets_.drawText("Confirm", 142, 255, kColWhite, FontSize::Tiny, false);
    drawButtonIcon(BtnIcon::Triangle, 196, 253, 13);
    assets_.drawText("Save", 212, 255, kColGold, FontSize::Tiny, false);
    assets_.drawText("|  SELECT: Mute  |  START: Exit", 262, 255, kColWhite, FontSize::Tiny, false);

    // Compact GitHub mini-popup (does NOT cover the whole screen!)
    if (lobby.githubOpen) {
        const int mx = 92;
        const int my = 74;
        const int mw = 296;
        const int mh = 104;
        drawPanel(mx, my, mw, mh, {20, 26, 34, 248}, kColGold);
        if (SDL_Texture* ghTex = assets_.githubIcon()) {
            SDL_Rect dst{mx + 14, my + 12, 24, 24};
            SDL_RenderCopy(r_, ghTex, nullptr, &dst);
        }
        assets_.drawText("BALATRO PSP - GITHUB", mx + 162, my + 16, kColGold, FontSize::Medium, true);
        drawPanel(mx + 14, my + 42, mw - 28, 22, kColSubPanel, {92, 168, 255, 255});
        assets_.drawText("github.com/Andre-SAZ/balatro-psp", kScreenWidth / 2, my + 47, kColBlue, FontSize::Small, true);
        assets_.drawText("by Andre (IFSP - Brazil)", mx + 92, my + 78, kColMuted, FontSize::Tiny, true);
        drawIconButton(mx + mw - 92, my + 72, 78, 22, {176, 46, 44, 255}, {255, 136, 128, 255},
                       BtnIcon::Circle, "CLOSE", kColWhite, FontSize::Tiny);
    }

    if (lobby.optionsOpen) {
        drawOptionsMenu(anim, lobby);
    }
}

void GameRenderer::drawOptionsMenu(const UIAnimator& anim, const LobbyUIState& lobby) {
    (void)anim;
    SDL_Rect bg{0, 0, kScreenWidth, kScreenHeight};
    SDL_SetRenderDrawColor(r_, 8, 12, 18, 196);
    SDL_RenderFillRect(r_, &bg);

    const int px = 94;
    const int py = 12;
    const int pw = 292;
    const int ph = 248;
    drawPanel(px, py, pw, ph, {22, 28, 36, 252}, kColGold);

    assets_.drawText(tr("ui.options", "OPTIONS"), kScreenWidth / 2, py + 5, kColGold, FontSize::Large, true);
    assets_.drawText(tr("ui.options_subtitle", "Settings are stored in your save (use SAVE to keep them)"),
                     kScreenWidth / 2, py + 24, kColMuted, FontSize::Micro, true);

    static constexpr const char* kSpeedLabels[3] = {"1x", "2x", "4x"};
    const int spdIdx = std::clamp(lobby.pause.speedLevel, 0, 2);
    const std::string musVal = lobby.pause.muted ? tr("ui.muted", "MUTED") : (std::to_string(lobby.pause.musicVolume) + "%");
    const std::string sfxVal = lobby.pause.muted ? tr("ui.muted", "MUTED") : (std::to_string(lobby.pause.sfxVolume) + "%");
    const std::string hcVal = lobby.profile.highContrastCards ? tr("ui.on", "ON") : tr("ui.off", "OFF");
    const std::string langVal = Localization::languageDisplayName(static_cast<Language>(lobby.profile.language));
    const std::string unlVal = lobby.confirmUnlockAll
        ? "CONFIRM? (NO RA)"
        : (lobby.profile.unlockAll ? "ON (NO RA)" : (lobby.profile.unlockAllUsed ? "OFF (NO RA)" : tr("ui.off", "OFF")));
    const char* resetLabel = lobby.confirmResetProfile
        ? tr("ui.confirm_reset_profile", "CONFIRM RESET PROFILE?")
        : tr("ui.reset_profile", "RESET PROFILE");

    struct Row {
        const char* label;
        std::string value;
        SDL_Color activeFill;
        bool hasArrows;
    };
    const Row rows[8] = {
        {tr("ui.game_speed", "GAME SPEED"),       kSpeedLabels[spdIdx], {34, 96, 174, 255},  true},
        {tr("ui.music_volume", "MUSIC VOLUME"),   musVal,               {34, 96, 174, 255},  true},
        {tr("ui.sfx_volume", "SFX VOLUME"),       sfxVal,               {34, 96, 174, 255},  true},
        {tr("ui.high_contrast", "HIGH CONTRAST"), hcVal,                {38, 124, 152, 255}, true},
        {tr("ui.language", "LANGUAGE"),           langVal,              {42, 134, 92, 255},  true},
        {tr("ui.unlock_all", "UNLOCK ALL"),       unlVal,               {118, 66, 168, 255}, true},
        {resetLabel,                              "",                   {186, 46, 44, 255},  false},
        {tr("ui.back", "BACK"),                   "",                   {40, 126, 76, 255},  false},
    };

    const int rx = px + 14;
    const int rw = pw - 28;
    const int rh = 19;
    for (int i = 0; i < 8; ++i) {
        const int ry = py + 39 + i * 23;
        const bool sel = (lobby.optionsCursor == i);
        drawPanel(rx, ry, rw, rh, sel ? rows[i].activeFill : kColSubPanel, sel ? kColGold : kColBorder);
        if (sel) {
            SDL_Rect hl{rx - 1, ry - 1, rw + 2, rh + 2};
            SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
            SDL_RenderDrawRect(r_, &hl);
        }
        if (rows[i].hasArrows) {
            assets_.drawText(rows[i].label, rx + 10, ry + 3, kColWhite, FontSize::Small, false);
            if (i == 3) {
                if (SDL_Texture* uiTex = assets_.uiAssets(lobby.profile.highContrastCards)) {
                    for (int s = 0; s < 4; ++s) {
                        SDL_Rect sSrc{s * 18, 18, 18, 18};
                        SDL_Rect sDst{rx + 124 + s * 14, ry + 3, 13, 13};
                        SDL_RenderCopy(r_, uiTex, &sSrc, &sDst);
                    }
                }
            }
            const std::string valTxt = "< " + rows[i].value + " >";
            const FontSize valSz = (i == 4) ? FontSize::Tiny : FontSize::Small;
            assets_.drawText(valTxt, rx + rw - (i == 4 ? 54 : 44), ry + (i == 4 ? 4 : 3), sel ? kColGold : kColWhite, valSz, true);
        } else {
            assets_.drawText(rows[i].label, rx + rw / 2, ry + 3, kColWhite, FontSize::Small, true);
        }
    }

    drawButtonIcon(BtnIcon::Cross, 114, py + ph - 18, 13);
    assets_.drawText("Confirm", 130, py + ph - 16, kColMuted, FontSize::Tiny, false);
    drawButtonIcon(BtnIcon::Left, 184, py + ph - 18, 13);
    drawButtonIcon(BtnIcon::Right, 198, py + ph - 18, 13);
    assets_.drawText("Adjust", 214, py + ph - 16, kColMuted, FontSize::Tiny, false);
    drawButtonIcon(BtnIcon::Circle, 266, py + ph - 18, 13);
    assets_.drawText("Back", 282, py + ph - 16, kColMuted, FontSize::Tiny, false);
}

void GameRenderer::drawDeckSelect(const UIAnimator& anim, const LobbyUIState& lobby) {
    drawLobbyBackground(anim.time());

    drawPanel(34, 12, 412, 248, {24, 30, 38, 245}, kColGold);

    // Mode tabs: L1 = Standard (Deck + Stake), R1 = Challenges
    const bool isChal = lobby.challengeMode;
    drawIconButton(46, 20, 186, 20, !isChal ? SDL_Color{32, 114, 216, 255} : kColSubPanel,
                   !isChal ? kColGold : kColBorder, BtnIcon::L1, tr("ui.standard_run", "STANDARD RUN"), kColWhite, FontSize::Tiny);

    drawIconButton(248, 20, 186, 20, isChal ? SDL_Color{184, 92, 34, 255} : kColSubPanel,
                   isChal ? kColGold : kColBorder, BtnIcon::R1, tr("ui.challenges_20", "CHALLENGES (20)"), kColWhite, FontSize::Tiny);

    bool canStartRun = true;
    if (!isChal) {
        const DeckType dt = static_cast<DeckType>(lobby.deckCursor % static_cast<int>(DeckType::Count));
        const DeckDef& def = getDeckDef(dt);
        const StakeId st = static_cast<StakeId>(lobby.stakeCursor % static_cast<int>(StakeId::Count));
        const StakeDef& sdef = getStakeDef(st);
        const bool deckUnlocked = lobby.profile.isDeckUnlocked(dt);
        const bool stakeUnlocked = deckUnlocked && lobby.profile.isStakeUnlocked(dt, st);
        canStartRun = deckUnlocked && stakeUnlocked;

        if (SDL_Texture* enh = assets_.enhancers()) {
            const int prevIdx = (lobby.deckCursor + static_cast<int>(DeckType::Count) - 1) % static_cast<int>(DeckType::Count);
            const int nextIdx = (lobby.deckCursor + 1) % static_cast<int>(DeckType::Count);
            const DeckType prevDt = static_cast<DeckType>(prevIdx);
            const DeckType nextDt = static_cast<DeckType>(nextIdx);
            const DeckDef& prevDef = getDeckDef(prevDt);
            const DeckDef& nextDef = getDeckDef(nextDt);
            const bool prevUnl = lobby.profile.isDeckUnlocked(prevDt);
            const bool nextUnl = lobby.profile.isDeckUnlocked(nextDt);

            SDL_SetTextureColorMod(enh, 150, 150, 150);
            SDL_Rect pSrc{(prevUnl ? prevDef.spriteCol : 4) * kCardW, (prevUnl ? prevDef.spriteRow : 0) * kCardH, kCardW, kCardH};
            SDL_Rect pDst{134, 62, kCardW, kCardH};
            SDL_RenderCopy(r_, enh, &pSrc, &pDst);

            SDL_Rect nSrc{(nextUnl ? nextDef.spriteCol : 4) * kCardW, (nextUnl ? nextDef.spriteRow : 0) * kCardH, kCardW, kCardH};
            SDL_Rect nDst{kScreenWidth - 134 - kCardW, 62, kCardW, kCardH};
            SDL_RenderCopy(r_, enh, &nSrc, &nDst);
            SDL_SetTextureColorMod(enh, 255, 255, 255);

            const int bob = static_cast<int>(std::sin(anim.time() * 3.0f) * 2.5f);
            const int cw = 48, ch = 64;
            const int cx = (kScreenWidth - cw) / 2;
            const int cy = 48 + bob;
            SDL_Rect sh{cx + 3, cy + 4, cw, ch};
            SDL_SetRenderDrawColor(r_, 0, 0, 0, 120);
            SDL_RenderFillRect(r_, &sh);

            if (!deckUnlocked) SDL_SetTextureColorMod(enh, 170, 170, 185);
            SDL_Rect cSrc{(deckUnlocked ? def.spriteCol : 4) * kCardW, (deckUnlocked ? def.spriteRow : 0) * kCardH, kCardW, kCardH};
            SDL_Rect cDst{cx, cy, cw, ch};
            SDL_RenderCopy(r_, enh, &cSrc, &cDst);
            SDL_SetTextureColorMod(enh, 255, 255, 255);

            // Highest beaten Stake sticker on top-right of Deck card
            const uint8_t maxSt = lobby.profile.deckMaxStake[static_cast<std::size_t>(dt)];
            if (deckUnlocked && maxSt > 0 && assets_.chips()) {
                const StakeDef& beatenDef = getStakeDef(static_cast<StakeId>(std::min<int>(7, maxSt - 1)));
                SDL_Rect bSrc{beatenDef.chipCol * 20, beatenDef.chipRow * 20, 20, 20};
                SDL_Rect bDst{cx + cw - 15, cy - 3, 18, 18};
                SDL_RenderCopy(r_, assets_.chips(), &bSrc, &bDst);
            }

            SDL_Color borderC = deckUnlocked ? kColGold : kColRed;
            SDL_SetRenderDrawColor(r_, borderC.r, borderC.g, borderC.b, 255);
            SDL_Rect hl{cx - 2, cy - 2, cw + 4, ch + 4};
            SDL_RenderDrawRect(r_, &hl);
        }

        if (!deckUnlocked) {
            assets_.drawText("<  " + std::string(locDeckName(dt)) + " [" + tr("ui.locked", "LOCKED") + "]  >",
                             kScreenWidth / 2, 118, kColRed, FontSize::Small, true);
            assets_.drawTextWrapped("Unlock: " + lobby.profile.deckUnlockRequirement(dt),
                                    kScreenWidth / 2, 134, 380, kColGold, FontSize::Small, true, true, 2);
        } else {
            assets_.drawText("<  " + std::string(locDeckName(dt)) + "  >  (" + tr("ui.wins", "Wins") + ": " +
                             std::to_string(lobby.profile.deckWins[static_cast<std::size_t>(dt)]) + ")",
                             kScreenWidth / 2, 118, kColWhite, FontSize::Small, true);
            assets_.drawTextWrapped(locDeckDesc(dt), kScreenWidth / 2, 134, 380, kColGold, FontSize::Small, true, true, 2);
        }

        // Stake selector bar (UP/DOWN)
        drawPanel(54, 160, 372, 46, kColSubPanel, stakeUnlocked ? kColGold : kColRed);
        if (SDL_Texture* chTex = assets_.chips()) {
            if (!stakeUnlocked) SDL_SetTextureColorMod(chTex, 110, 110, 110);
            SDL_Rect cSrc{sdef.chipCol * 20, sdef.chipRow * 20, 20, 20};
            SDL_Rect cDst{64, 172, 22, 22};
            SDL_RenderCopy(r_, chTex, &cSrc, &cDst);
            SDL_SetTextureColorMod(chTex, 255, 255, 255);
        }
        drawButtonIcon(BtnIcon::Up, 90, 164, 13);
        drawButtonIcon(BtnIcon::Down, 90, 187, 13);
        const std::string stTitle = std::string(locStakeName(st)) + " (" + std::to_string(lobby.stakeCursor + 1) + "/8)" +
                                    (stakeUnlocked ? "" : (std::string(" [") + tr("ui.locked", "LOCKED") + "]"));
        assets_.drawText(stTitle, 260, 163, stakeUnlocked ? kColWhite : kColRed, FontSize::Small, true);
        const std::string stDesc = stakeUnlocked
            ? std::string(locStakeDesc(st))
            : (deckUnlocked ? "Win Ante 8 on the previous Stake with this Deck" : "Unlock this Deck first");
        assets_.drawTextWrapped(stDesc, 260, 179, 306,
                                stakeUnlocked ? SDL_Color{170, 216, 255, 255} : kColMuted,
                                FontSize::Small, true, true, 2);
    } else {
        const bool chalUnlocked = lobby.profile.areChallengesUnlocked();
        canStartRun = chalUnlocked;
        const int cMax = static_cast<int>(ChallengeId::Count) - 1;
        const int cIdx = std::clamp(lobby.challengeCursor, 1, cMax);
        const ChallengeDef& cdef = getChallengeDef(static_cast<ChallengeId>(cIdx));

        const bool completed = lobby.profile.isChallengeCompleted(static_cast<ChallengeId>(cIdx));
        drawPanel(54, 54, 372, 148, kColSubPanel, chalUnlocked ? (completed ? kColGreen : kColGold) : kColRed);
        if (!chalUnlocked) {
            assets_.drawText("CHALLENGES LOCKED", kScreenWidth / 2, 82, kColRed, FontSize::Large, true);
            assets_.drawText("Win a run with 5 different Decks to unlock (" +
                             std::to_string(lobby.profile.distinctDecksWon()) + "/5)",
                             kScreenWidth / 2, 120, kColGold, FontSize::Small, true);
            assets_.drawText("Or press SELECT to toggle Unlock All",
                             kScreenWidth / 2, 152, kColMuted, FontSize::Tiny, true);
        } else {
            // Challenge Deck card back (enhancers.png col 0 row 4) on left
            if (SDL_Texture* enh = assets_.enhancers()) {
                SDL_Rect cSrc{0 * kCardW, 4 * kCardH, kCardW, kCardH};
                SDL_Rect cDst{68, 78, 42, 56};
                SDL_RenderCopy(r_, enh, &cSrc, &cDst);
                if (completed && assets_.trophy()) {
                    SDL_Rect tDst{94, 72, 20, 20};
                    SDL_RenderCopy(r_, assets_.trophy(), nullptr, &tDst);
                }
            }
            const ChallengeId curCid = static_cast<ChallengeId>(cIdx);
            const std::string hdr = std::string(tr("ui.challenge", "CHALLENGE")) + " " + std::to_string(cIdx) + " / " + std::to_string(cMax) +
                                    "  (" + std::to_string(lobby.profile.completedChallengeCount()) + "/" +
                                    std::to_string(cMax) + ")";
            assets_.drawText(hdr, 266, 64, completed ? kColGreen : kColMuted, FontSize::Tiny, true);
            assets_.drawText("<  " + std::string(locChalName(curCid)) + "  >",
                             266, 84, kColGold, FontSize::Medium, true);
            if (completed) {
                assets_.drawText(tr("ui.completed", "[COMPLETED]"), 266, 106, kColGreen, FontSize::Tiny, true);
            }
            assets_.drawTextWrapped(locChalDesc(curCid), 266, completed ? 122 : 114, 286, kColWhite, FontSize::Small, true, true, 3);
            assets_.drawText(tr("ui.beat_ante_8", "Beat Ante 8 under special rules!"), 266, 176, kColMuted, FontSize::Tiny, true);
        }
    }

    drawIconButton(64, 214, 114, 24,
                   canStartRun ? SDL_Color{32, 114, 216, 255} : SDL_Color{42, 48, 56, 220},
                   canStartRun ? SDL_Color{132, 200, 255, 255} : kColBorder,
                   BtnIcon::Cross, canStartRun ? tr("ui.start_run", "START RUN") : tr("ui.locked", "LOCKED"),
                   canStartRun ? kColWhite : kColMuted, FontSize::Small);

    const std::string seedBtnTxt = lobby.customSeed.empty() ? "SEED: RNG" : ("SEED:" + lobby.customSeed.substr(0, 6));
    drawIconButton(184, 214, 112, 24, {96, 62, 148, 255}, kColGold,
                   BtnIcon::Triangle, seedBtnTxt, kColWhite, FontSize::Tiny);

    drawIconButton(302, 214, 114, 24, {184, 52, 48, 255}, {255, 136, 128, 255},
                   BtnIcon::Circle, tr("ui.back", "BACK"), kColWhite, FontSize::Small);

    if (lobby.confirmUnlockAll) {
        assets_.drawText("WARNING: Unlock All permanently disables Achievements on P" +
                         std::to_string(lobby.profileSlot + 1) + "! Press SELECT again.",
                         kScreenWidth / 2, 244, kColRed, FontSize::Tiny, true);
    } else {
        const std::string uTag = lobby.profile.unlockAll
            ? "ON (Achievements Disabled)"
            : (lobby.profile.unlockAllUsed ? "OFF (Achievements Disabled)" : "OFF");
        assets_.drawText("SELECT: Unlock All [" + uTag + "]  |  Profile P" + std::to_string(lobby.profileSlot + 1),
                         kScreenWidth / 2, 244,
                         lobby.profile.areAchievementsDisabled() ? kColGold : kColMuted, FontSize::Tiny, true);
    }

    if (lobby.editingSeed) {
        SDL_Rect dim{0, 0, kScreenWidth, kScreenHeight};
        SDL_SetRenderDrawColor(r_, 8, 12, 18, 190);
        SDL_RenderFillRect(r_, &dim);

        drawPanel(78, 64, 324, 144, {22, 28, 36, 250}, kColGold);
        assets_.drawText("CUSTOM RUN SEED", kScreenWidth / 2, 74, kColGold, FontSize::Medium, true);
        assets_.drawText("Use UP/DN to change letter, L/R to move", kScreenWidth / 2, 96, kColMuted, FontSize::Tiny, true);

        const std::string shown = lobby.customSeed.empty() ? "BALATRO1" : lobby.customSeed;
        for (int i = 0; i < 8; ++i) {
            const int bx = 104 + i * 34;
            const int by = 118;
            const bool sel = (i == lobby.seedCharIdx);
            drawPanel(bx, by, 30, 34, sel ? SDL_Color{34, 96, 174, 255} : kColSubPanel, sel ? kColGold : kColBorder);
            std::string ch(1, i < static_cast<int>(shown.size()) ? shown[i] : 'A');
            assets_.drawText(ch, bx + 15, by + 8, sel ? kColGold : kColWhite, FontSize::Medium, true);
        }

        drawIconButton(96, 168, 92, 22, {42, 132, 74, 255}, kColGreen,
                       BtnIcon::Cross, "CONFIRM", kColWhite, FontSize::Tiny);
        drawIconButton(194, 168, 92, 22, {168, 108, 32, 255}, kColGold,
                       BtnIcon::Square, "RANDOM", kColWhite, FontSize::Tiny);
        drawIconButton(292, 168, 92, 22, {168, 46, 44, 255}, {255, 136, 128, 255},
                       BtnIcon::Circle, "CANCEL", kColWhite, FontSize::Tiny);
    }
}

void GameRenderer::drawCollection(const UIAnimator& anim, const LobbyUIState& lobby) {
    drawLobbyBackground(anim.time());

    drawPanel(12, 10, 456, 252, {24, 30, 38, 246}, kColBorder);

    const bool isJokers = (lobby.collectionTab == 0);
    const int cols = 10;
    const int perPage = 20;
    const int totalJokers = totalJokerCount();
    const int totalCons = static_cast<int>(ConsumableId::Count);
    const int discJokers = lobby.profile.unlockAll ? totalJokers : lobby.profile.discoveredJokerCount();
    const int discCons = lobby.profile.unlockAll ? totalCons : lobby.profile.discoveredConsumableCount();
    const int total = isJokers ? totalJokers : totalCons;
    const int totalPages = std::max(1, (total + perPage - 1) / perPage);
    const int curPage = std::clamp(lobby.collectionCursor / perPage, 0, totalPages - 1);
    const int pageStart = curPage * perPage;
    const int pageEnd = std::min(total, pageStart + perPage);

    auto isEntryDiscovered = [&](int idx) -> bool {
        if (isJokers) {
            return idx >= 0 &&
                   idx < static_cast<int>(lobby.profile.discoveredJokers.size()) &&
                   lobby.profile.discoveredJokers[idx] != 0;
        }
        return idx >= 0 &&
               idx < static_cast<int>(lobby.profile.discoveredConsumables.size()) &&
               lobby.profile.discoveredConsumables[idx] != 0;
    };

    // Tabs (show discovered / total progress)
    drawIconButton(22, 18, 166, 22, isJokers ? SDL_Color{32, 114, 216, 255} : kColSubPanel,
                   isJokers ? kColGold : kColBorder, BtnIcon::L1,
                   "JOKERS " + std::to_string(discJokers) + "/" + std::to_string(totalJokers) +
                       (isJokers ? (" (" + std::to_string(curPage + 1) + "/" + std::to_string(totalPages) + ")") : ""),
                   kColWhite, FontSize::Tiny);

    drawIconButton(192, 18, 178, 22, !isJokers ? SDL_Color{174, 82, 184, 255} : kColSubPanel,
                   !isJokers ? kColGold : kColBorder, BtnIcon::R1,
                   "ITEMS " + std::to_string(discCons) + "/" + std::to_string(totalCons) +
                       (!isJokers ? (" (" + std::to_string(curPage + 1) + "/" + std::to_string(totalPages) + ")") : ""),
                   kColWhite, FontSize::Tiny);

    drawIconButton(376, 18, 82, 22, {184, 52, 48, 255}, {255, 136, 128, 255},
                   BtnIcon::Circle, "BACK", kColWhite, FontSize::Tiny);

    for (int i = pageStart; i < pageEnd; ++i) {
        const int localIdx = i - pageStart;
        const int r = localIdx / cols;
        const int c = localIdx % cols;
        const int sx = 28 + c * 43;
        const int sy = 50 + r * 56;
        const bool focused = (i == lobby.collectionCursor);
        const bool revealed = lobby.profile.unlockAll || isEntryDiscovered(i);

        if (revealed) {
            if (isJokers) {
                drawJokerSprite(static_cast<JokerId>(i), sx, sy, focused, false);
            } else {
                drawConsumableSprite(static_cast<ConsumableId>(i), sx, sy, focused);
            }
        } else {
            // Undiscovered silhouette card (official ? sprite from enhancers.png (5,3) / (6,3))
            SDL_Rect shadow{sx + 2, sy + 3, kCardW, kCardH};
            SDL_SetRenderDrawColor(r_, 0, 0, 0, 105);
            SDL_RenderFillRect(r_, &shadow);

            if (SDL_Texture* enh = assets_.enhancers()) {
                const int qCol = isJokers ? 5 : 6;
                SDL_Rect qSrc{qCol * kCardW, 3 * kCardH, kCardW, kCardH};
                SDL_Rect qDst{sx, sy, kCardW, kCardH};
                SDL_RenderCopy(r_, enh, &qSrc, &qDst);
            } else {
                drawPanel(sx, sy, kCardW, kCardH, {28, 34, 46, 255}, focused ? kColGold : SDL_Color{62, 74, 92, 255});
                assets_.drawText("?", sx + kCardW / 2, sy + 15,
                                 focused ? kColGold : SDL_Color{104, 118, 138, 255}, FontSize::Medium, true);
            }

            if (focused) {
                SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
                SDL_Rect r1{sx - 1, sy - 1, kCardW + 2, kCardH + 2};
                SDL_Rect r2{sx - 2, sy - 2, kCardW + 4, kCardH + 4};
                SDL_RenderDrawRect(r_, &r1);
                SDL_RenderDrawRect(r_, &r2);
            }
        }
    }

    // Status / navigation hint strip between grid and detail bar
    if (lobby.profile.unlockAll) {
        assets_.drawText("UNLOCK ALL ACTIVE - All collection entries revealed (Achievements Disabled)",
                         240, 174, kColGold, FontSize::Tiny, true);
    } else {
        assets_.drawText("D-Pad: Browse  |  Square: Next Page  |  L1/R1: Switch Tab  |  ?: Not Discovered",
                         240, 174, kColMuted, FontSize::Tiny, true);
    }

    // Selected item details bar
    const bool selDiscovered = isEntryDiscovered(lobby.collectionCursor);
    const bool selRevealed = lobby.profile.unlockAll || selDiscovered;
    drawPanel(22, 196, 436, 58, kColSubPanel, selRevealed ? kColGold : kColBorder);

    if (isJokers && lobby.collectionCursor < totalJokers) {
        const JokerId jid = static_cast<JokerId>(lobby.collectionCursor);
        const auto& d = getJokerDef(jid);
        if (selRevealed) {
            const std::string tag = (lobby.profile.unlockAll && !selDiscovered) ? "  [Unlock All]" : "";
            drawRarityBadge(d.rarity, 28, 201, false);
            assets_.drawText("#" + std::to_string(lobby.collectionCursor + 1) + " " + locJokerName(jid) +
                             "  ($" + std::to_string(d.cost) + ")" + tag,
                             262, 200, kColGold, FontSize::Small, true);
            assets_.drawTextWrapped(locJokerDesc(jid), 240, 218, 416, kColWhite, FontSize::Small, true, true, 2);
        } else {
            assets_.drawText("#" + std::to_string(lobby.collectionCursor + 1) + " ???  [" + tr("ui.not_discovered", "Not Discovered") + "]",
                             240, 200, kColMuted, FontSize::Small, true);
            const std::string hint = (d.rarity == 4)
                ? "Find this Legendary Joker via The Soul Spectral card during a run to discover it."
                : "Buy or acquire this Joker during a run to discover it in your Collection.";
            assets_.drawTextWrapped(hint, 240, 218, 416, kColMuted, FontSize::Small, true, true, 2);
        }
    } else if (!isJokers && lobby.collectionCursor < totalCons) {
        const ConsumableId cid = static_cast<ConsumableId>(lobby.collectionCursor);
        const auto& d = getConsumableDef(cid);
        const char* kindStr = (d.kind == ConsumableKind::Planet) ? "[Planet] "
                            : (d.kind == ConsumableKind::Spectral ? "[Spectral] " : "[Tarot] ");
        if (selRevealed) {
            const std::string tag = (lobby.profile.unlockAll && !selDiscovered) ? "  [Unlock All]" : "";
            assets_.drawText(std::string(kindStr) + locConsName(cid) + "   ($" + std::to_string(d.cost) + ")" + tag,
                             240, 200, kColGold, FontSize::Small, true);
            assets_.drawTextWrapped(locConsDesc(cid), 240, 218, 416, kColWhite, FontSize::Small, true, true, 2);
        } else {
            assets_.drawText(std::string(kindStr) + "???  [" + tr("ui.not_discovered", "Not Discovered") + "]",
                             240, 200, kColMuted, FontSize::Small, true);
            assets_.drawTextWrapped("Acquire or use this card during a run to discover it in your Collection.",
                                    240, 218, 416, kColMuted, FontSize::Small, true, true, 2);
        }
    }
}

void GameRenderer::drawBlindSelect(const GameState& game, const UIAnimator& anim,
                                   FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby) {
    drawBackground(anim.time());
    drawSidebar(game, anim);
    const bool trayFocus = (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables);
    drawJokerAndConsumableTrays(game, anim, trayFocus ? focusZone : FocusZone::Hand,
                                trayFocus ? cursorIdx : -1, trayFocus && lobby.traySelected);

    // 3 Blind cards side by side for current Ante
    const BlindType types[3] = {BlindType::Small, BlindType::Big, BlindType::Boss};
    const int curIdx = static_cast<int>(game.blindType());

    for (int i = 0; i < 3; ++i) {
        const int stLvl = static_cast<int>(game.stake());
        BlindInfo bi = (types[i] == BlindType::Boss)
                           ? createBlindInfo(game.ante(), BlindType::Boss, game.currentAnteBoss(), stLvl)
                           : createBlindInfo(game.ante(), types[i], stLvl);
        if (game.deckType() == DeckType::Plasma) {
            bi.targetScore *= 2;
        }
        const int bx = 130 + i * 116;
        const int by = (i == curIdx) ? 74 : 84;
        const int bw = 110;
        const int bh = (i == curIdx) ? 162 : 148;

        SDL_Color headerCol{36, 76, 114, 255};
        if (i == 1) headerCol = {138, 80, 26, 255};
        if (i == 2) headerCol = {124, 34, 62, 255};

        const bool isActive = (i == curIdx);
        const bool isPast = (i < curIdx);
        const bool wasSkipped = isPast && ((game.skippedBlindsMask() & (1u << i)) != 0);

        drawPanel(bx, by, bw, bh, isPast ? SDL_Color{20, 24, 28, 200} : kColPanel,
                  (isActive && !trayFocus) ? kColGold : kColBorder);
        drawPanel(bx + 4, by + 4, bw - 8, 22, isPast ? SDL_Color{34, 40, 46, 220} : headerCol,
                  (isActive && !trayFocus) ? kColGold : kColBorder);
        assets_.drawText(locBlindName(bi), bx + bw / 2, by + 9, kColWhite, FontSize::Tiny, true);

        if (SDL_Texture* bChips = assets_.blindChips()) {
            const int idx = bi.chipIconIndex;
            SDL_Rect src{(idx % 8) * 24, (idx / 8) * 24, 24, 24};
            SDL_Rect dst{bx + (bw - 28) / 2, by + 32, 28, 28};
            SDL_RenderCopy(r_, bChips, &src, &dst);
        }

        assets_.drawText(tr("ui.score_at_least", "Score at least"), bx + bw / 2, by + 62, kColMuted, FontSize::Tiny, true);
        assets_.drawText(formatCompactNum(bi.targetScore), bx + bw / 2, by + 73, kColRed, FontSize::Medium, true);
        assets_.drawText(std::string(tr("ui.reward", "Reward")) + ": $" + std::to_string(bi.rewardMoney), bx + bw / 2, by + 93, kColGold, FontSize::Tiny, true);
        if (i == 2) {
            assets_.drawTextWrapped(locBlindDesc(bi), bx + bw / 2, by + 104, bw - 10,
                                    {255, 168, 178, 255}, FontSize::Micro, true, true, 2);
        } else if (!isPast) {
            const SkipTagId tid = (i == 0) ? game.smallBlindTag() : game.bigBlindTag();
            const SkipTagDef& tdef = getSkipTagDef(tid);
            if (SDL_Texture* ttex = assets_.tags()) {
                SDL_Rect tSrc{tdef.spriteCol * 24, tdef.spriteRow * 24, 24, 24};
                SDL_Rect tDst{bx + 6, by + 104, 16, 16};
                SDL_RenderCopy(r_, ttex, &tSrc, &tDst);
            }
            assets_.drawText(locTagName(tid), bx + 25, by + 107, {158, 226, 255, 255}, FontSize::Tiny, false, false);
        }

        if (isPast) {
            assets_.drawText(wasSkipped ? tr("ui.skipped", "SKIPPED") : tr("ui.defeated", "DEFEATED"), bx + bw / 2, by + 124,
                             wasSkipped ? kColGold : kColGreen, FontSize::Small, true);
        } else if (isActive) {
            drawIconButton(bx + 10, by + 122, bw - 20, 18, {32, 114, 216, 255}, {132, 200, 255, 255},
                           BtnIcon::Cross, tr("ui.select", "SELECT"), kColWhite, FontSize::Tiny);

            if (i < 2) {
                drawIconButton(bx + 10, by + 143, bw - 20, 16, {184, 52, 48, 255}, {255, 136, 128, 255},
                               BtnIcon::Triangle, tr("ui.skip_tag", "SKIP TAG"), kColWhite, FontSize::Tiny);
            }
        } else {
            assets_.drawText(tr("ui.upcoming", "UPCOMING"), bx + bw / 2, by + 126, kColMuted, FontSize::Tiny, true);
        }
    }

    if (trayFocus) {
        drawTooltipBar(game, focusZone, cursorIdx);
        drawTraySelectionPopup(game, anim, focusZone, cursorIdx, lobby);
    }

    // Show queued deferred tags or last tag message
    if (!game.pendingTags().empty()) {
        const int nTags = static_cast<int>(game.pendingTags().size());
        const int showN = std::min(nTags, 6);
        if (SDL_Texture* ttex = assets_.tags()) {
            for (int k = 0; k < showN; ++k) {
                const SkipTagDef& td = getSkipTagDef(game.pendingTags()[k]);
                SDL_Rect tSrc{td.spriteCol * 24, td.spriteRow * 24, 24, 24};
                SDL_Rect tDst{130 + k * 20, 232, 16, 16};
                SDL_RenderCopy(r_, ttex, &tSrc, &tDst);
            }
        }
        const SkipTagDef& lastTd = getSkipTagDef(game.pendingTags().back());
        assets_.drawText("Queued: " + std::string(lastTd.name) +
                         (nTags > 1 ? (" (+" + std::to_string(nTags - 1) + ")") : ""),
                         134 + showN * 20, 235, kColGold, FontSize::Tiny, false, false);
    } else if (!game.lastMessage().empty()) {
        assets_.drawText(game.lastMessage(), 300, 236, kColGold, FontSize::Tiny, true, false);
    }

    drawPanel(128, 248, 344, 20, {22, 28, 34, 230}, kColBorder);
    if (trayFocus) {
        drawButtonIcon(BtnIcon::Cross, 136, 251, 14);
        assets_.drawText(lobby.traySelected ? "Place/Use" : "Select", 153, 253, kColWhite, FontSize::Tiny, false);
        drawButtonIcon(BtnIcon::Circle, 218, 251, 14);
        assets_.drawText(lobby.traySelected ? "Sell" : "Back", 235, 253, kColGold, FontSize::Tiny, false);
        drawButtonIcon(BtnIcon::Down, 282, 251, 14);
        assets_.drawText("Blinds", 299, 253, kColMuted, FontSize::Tiny, false);
    } else {
        drawButtonIcon(BtnIcon::Cross, 134, 251, 14);
        assets_.drawText("Play", 150, 253, kColWhite, FontSize::Tiny, false);
        drawButtonIcon(BtnIcon::Triangle, 184, 251, 14);
        assets_.drawText("Skip", 200, 253, kColWhite, FontSize::Tiny, false);
        drawButtonIcon(BtnIcon::Up, 236, 251, 14);
        assets_.drawText("Trays", 252, 253, kColWhite, FontSize::Tiny, false);
        drawButtonIcon(BtnIcon::Circle, 294, 251, 14);
        assets_.drawText("Info", 310, 253, kColGold, FontSize::Tiny, false);
        assets_.drawText("| START: Pause", 344, 253, kColMuted, FontSize::Tiny, false);
    }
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

void GameRenderer::drawEditionOverlay(Edition edition, int x, int y) {
    if (edition == Edition::Base) return;

    SDL_Color wash{0, 0, 0, 0};
    SDL_Color edge{255, 255, 255, 220};
    SDL_Color badgeBg{30, 36, 44, 235};
    const char* badge = "";

    switch (edition) {
        case Edition::Foil:
            wash = {150, 215, 255, 58};
            edge = {175, 230, 255, 235};
            badgeBg = {42, 92, 138, 240};
            badge = "F";
            break;
        case Edition::Holographic:
            wash = {235, 108, 220, 62};
            edge = {255, 136, 238, 235};
            badgeBg = {138, 38, 126, 240};
            badge = "H";
            break;
        case Edition::Polychrome: {
            const float ph = frameTime_ * 3.5f + static_cast<float>(x) * 0.03f;
            const Uint8 rr = static_cast<Uint8>(165 + 85 * std::sin(ph));
            const Uint8 gg = static_cast<Uint8>(165 + 85 * std::sin(ph + 2.094f));
            const Uint8 bb = static_cast<Uint8>(165 + 85 * std::sin(ph + 4.188f));
            wash = {rr, gg, bb, 66};
            edge = {rr, gg, bb, 245};
            badgeBg = {64, 42, 118, 240};
            badge = "P";
            break;
        }
        case Edition::Negative:
            wash = {22, 12, 46, 122};
            edge = {176, 124, 255, 245};
            badgeBg = {32, 16, 62, 245};
            badge = "N";
            break;
        default:
            return;
    }

    SDL_Rect fill{x + 1, y + 1, kCardW - 2, kCardH - 2};
    SDL_SetRenderDrawColor(r_, wash.r, wash.g, wash.b, wash.a);
    SDL_RenderFillRect(r_, &fill);

    SDL_Rect border{x, y, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, edge.r, edge.g, edge.b, edge.a);
    SDL_RenderDrawRect(r_, &border);

    // Compact top-right edition badge
    const int bx = x + kCardW - 10;
    const int by = y + 1;
    drawPanel(bx, by, 9, 10, badgeBg, edge);
    assets_.drawText(badge, bx + 5, by, kColWhite, FontSize::Tiny, true, false);
}

void GameRenderer::drawEditionSideBox(Edition edition, int cardX, int cardY, bool preferLeft, bool placeBelow) {
    if (edition == Edition::Base) return;

    const char* title = "";
    const char* bonus = "";
    SDL_Color fill{24, 30, 40, 248};
    SDL_Color border{200, 220, 240, 255};
    SDL_Color titleCol{245, 245, 240, 255};
    SDL_Color bonusCol{245, 245, 240, 255};

    switch (edition) {
        case Edition::Foil:
            title = "Foil";
            bonus = "+50 Chips";
            fill = {20, 44, 78, 248};
            border = {132, 212, 255, 255};
            titleCol = {170, 228, 255, 255};
            bonusCol = {104, 198, 255, 255};
            break;
        case Edition::Holographic:
            title = "Holo";
            bonus = "+10 Mult";
            fill = {68, 22, 66, 248};
            border = {255, 136, 238, 255};
            titleCol = {255, 176, 246, 255};
            bonusCol = {255, 112, 118, 255};
            break;
        case Edition::Polychrome: {
            const float ph = frameTime_ * 3.5f + static_cast<float>(cardX) * 0.03f;
            const Uint8 rr = static_cast<Uint8>(165 + 85 * std::sin(ph));
            const Uint8 gg = static_cast<Uint8>(165 + 85 * std::sin(ph + 2.094f));
            const Uint8 bb = static_cast<Uint8>(165 + 85 * std::sin(ph + 4.188f));
            title = "Poly";
            bonus = "X1.5 Mult";
            fill = {44, 24, 74, 248};
            border = {rr, gg, bb, 255};
            titleCol = {rr, gg, bb, 255};
            bonusCol = {255, 128, 118, 255};
            break;
        }
        case Edition::Negative:
            title = "Negative";
            bonus = "+1 Slot";
            fill = {24, 14, 48, 250};
            border = {178, 126, 255, 255};
            titleCol = {208, 166, 255, 255};
            bonusCol = {242, 236, 255, 255};
            break;
        default:
            return;
    }

    const int bw = 54;
    const int bh = 26;
    const int rightX = cardX + kCardW + 4;
    const int leftX = cardX - bw - 4;
    int bx = rightX;
    int by = std::clamp(cardY + (kCardH - bh) / 2, 6, kScreenHeight - bh - 6);
    if (placeBelow) {
        bx = std::clamp(cardX + (kCardW - bw) / 2, 126, kScreenWidth - bw - 4);
        by = std::clamp(cardY + kCardH + 4, 6, kScreenHeight - bh - 6);
    } else {
        if (preferLeft) {
            bx = (leftX >= 126) ? leftX : rightX;
        } else if (rightX + bw > kScreenWidth - 4) {
            bx = leftX;
        }
        bx = std::clamp(bx, 126, kScreenWidth - bw - 4);
    }

    SDL_Rect sh{bx + 2, by + 2, bw, bh};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 140);
    SDL_RenderFillRect(r_, &sh);

    drawPanel(bx, by, bw, bh, fill, border);
    assets_.drawText(title, bx + bw / 2, by + 3, titleCol, FontSize::Micro, true, false);
    assets_.drawText(bonus, bx + bw / 2, by + 14, bonusCol, FontSize::Micro, true, false);
}

void GameRenderer::drawCard(const Card& card, int x, int y, bool focused, bool dimmed, bool glow,
                            DeckType deckBack, bool forcedLock) {
    SDL_Rect shadow{x + 2, y + 3, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, dimmed ? 55 : 105);
    SDL_RenderFillRect(r_, &shadow);

    SDL_Texture* enh = assets_.enhancers();
    SDL_Texture* deck = assets_.deck(highContrast_);
    const Uint8 mod = dimmed ? 155 : 255;

    SDL_Rect dst{x, y, kCardW, kCardH};
    if (card.faceDown) {
        if (enh) {
            const DeckDef& backDef = getDeckDef(deckBack);
            SDL_SetTextureColorMod(enh, mod, mod, mod);
            SDL_Rect backSrc{backDef.spriteCol * kCardW, backDef.spriteRow * kCardH, kCardW, kCardH};
            SDL_RenderCopy(r_, enh, &backSrc, &dst);
            SDL_SetTextureColorMod(enh, 255, 255, 255);
        } else {
            drawPanel(x, y, kCardW, kCardH, {92, 34, 42, 255}, kColBorder);
        }
    } else {
        if (enh) {
            int baseCol = 1, baseRow = 0;
            switch (card.enhancement) {
                case Enhancement::Bonus: baseCol = 1; baseRow = 1; break;
                case Enhancement::Mult:  baseCol = 2; baseRow = 1; break;
                case Enhancement::Wild:  baseCol = 3; baseRow = 1; break;
                case Enhancement::Lucky: baseCol = 4; baseRow = 1; break;
                case Enhancement::Glass: baseCol = 5; baseRow = 1; break;
                case Enhancement::Steel: baseCol = 6; baseRow = 1; break;
                case Enhancement::Stone: baseCol = 5; baseRow = 0; break;
                case Enhancement::Gold:  baseCol = 6; baseRow = 0; break;
                default: break;
            }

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
        if (enh && card.seal != Seal::None) {
            int sealCol = 2, sealRow = 0;
            switch (card.seal) {
                case Seal::Gold:   sealCol = 2; sealRow = 0; break;
                case Seal::Purple: sealCol = 4; sealRow = 4; break;
                case Seal::Red:    sealCol = 5; sealRow = 4; break;
                case Seal::Blue:   sealCol = 6; sealRow = 4; break;
                default: break;
            }
            SDL_SetTextureColorMod(enh, mod, mod, mod);
            SDL_Rect sealSrc{sealCol * kCardW, sealRow * kCardH, kCardW, kCardH};
            SDL_RenderCopy(r_, enh, &sealSrc, &dst);
            SDL_SetTextureColorMod(enh, 255, 255, 255);
        }

        drawEditionOverlay(card.edition, x, y);

        if (card.debuffed) {
            SDL_SetRenderDrawColor(r_, 220, 46, 46, 230);
            SDL_RenderDrawLine(r_, x + 4, y + 4, x + kCardW - 5, y + kCardH - 5);
            SDL_RenderDrawLine(r_, x + 5, y + 4, x + kCardW - 4, y + kCardH - 5);
            SDL_RenderDrawLine(r_, x + kCardW - 5, y + 4, x + 4, y + kCardH - 5);
            SDL_RenderDrawLine(r_, x + kCardW - 4, y + 4, x + 5, y + kCardH - 5);
        }
    }

    if (forcedLock) {
        SDL_Rect lk{x - 1, y - 1, kCardW + 2, kCardH + 2};
        SDL_SetRenderDrawColor(r_, 72, 224, 255, 255);
        SDL_RenderDrawRect(r_, &lk);
        drawPanel(x + 2, y + kCardH - 11, kCardW - 4, 10, {16, 68, 96, 240}, {104, 232, 255, 255});
        assets_.drawText("LOCK", x + kCardW / 2, y + kCardH - 11, kColWhite, FontSize::Tiny, true, false);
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

void GameRenderer::drawJokerSprite(JokerId id, int x, int y, bool focused, bool glow,
                                   Edition edition, bool disabled, bool faceDown, DeckType deckBack,
                                   bool eternal, int perishableRounds, bool rental) {
    const JokerDef& def = getJokerDef(id);
    SDL_Rect shadow{x + 2, y + 3, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 105);
    SDL_RenderFillRect(r_, &shadow);

    const bool isInactive = disabled || (perishableRounds == 0);
    const bool isWee = (id == JokerId::J_Wee && !faceDown);
    const int dw = isWee ? 27 : kCardW;
    const int dh = isWee ? 36 : kCardH;
    const int dx = isWee ? (x + (kCardW - dw) / 2) : x;
    const int dy = isWee ? (y + (kCardH - dh) / 2) : y;
    SDL_Rect dst{dx, dy, dw, dh};
    if (faceDown) {
        if (SDL_Texture* enh = assets_.enhancers()) {
            const DeckDef& backDef = getDeckDef(deckBack);
            SDL_Rect backSrc{backDef.spriteCol * kCardW, backDef.spriteRow * kCardH, kCardW, kCardH};
            SDL_RenderCopy(r_, enh, &backSrc, &dst);
        } else {
            drawPanel(x, y, kCardW, kCardH, {92, 34, 42, 255}, kColGold);
        }
        assets_.drawText("?", x + kCardW / 2, y + 16, kColGold, FontSize::Medium, true);
    } else {
        SDL_Texture* tex = (def.spriteRow < 8) ? assets_.jokers0() : assets_.jokers1();
        if (tex) {
            if (isInactive) SDL_SetTextureColorMod(tex, 130, 130, 130);
            SDL_Rect src{def.spriteCol * kCardW, (def.spriteRow % 8) * kCardH, kCardW, kCardH};
            SDL_RenderCopy(r_, tex, &src, &dst);
            if (isInactive) SDL_SetTextureColorMod(tex, 255, 255, 255);
        }

        // Floating soul_pos overlays for the 5 Legendary Jokers & Hologram (jokers_1.png row 1)
        int soulCol = -1;
        switch (id) {
            case JokerId::J_Hologram:  soulCol = 2; break;
            case JokerId::J_Caino:     soulCol = 3; break;
            case JokerId::J_Triboulet: soulCol = 4; break;
            case JokerId::J_Yorick:    soulCol = 5; break;
            case JokerId::J_Chicot:    soulCol = 6; break;
            case JokerId::J_Perkeo:    soulCol = 7; break;
            default: break;
        }
        if (soulCol >= 0) {
            if (SDL_Texture* j1 = assets_.jokers1()) {
                const int floatY = static_cast<int>(std::sin(frameTime_ * 3.0f + static_cast<float>(x) * 0.05f) * 2.0f);
                if (isInactive) SDL_SetTextureColorMod(j1, 130, 130, 130);
                SDL_Rect sSrc{soulCol * kCardW, 1 * kCardH, kCardW, kCardH};
                SDL_Rect sDst{dx, dy + floatY, dw, dh};
                SDL_RenderCopy(r_, j1, &sSrc, &sDst);
                if (isInactive) SDL_SetTextureColorMod(j1, 255, 255, 255);
            }
        }

        drawEditionOverlay(edition, dx, dy);

        if (SDL_Texture* stTex = assets_.stickers()) {
            if (eternal) {
                SDL_Rect sSrc{0, 0, kCardW, kCardH};
                SDL_RenderCopy(r_, stTex, &sSrc, &dst);
            }
            if (perishableRounds >= 0) {
                SDL_Rect sSrc{0, 2 * kCardH, kCardW, kCardH};
                SDL_RenderCopy(r_, stTex, &sSrc, &dst);
            }
            if (rental) {
                SDL_Rect sSrc{1 * kCardW, 2 * kCardH, kCardW, kCardH};
                SDL_RenderCopy(r_, stTex, &sSrc, &dst);
            }
        }

        if (isInactive) {
            SDL_SetRenderDrawColor(r_, 226, 48, 48, 235);
            SDL_RenderDrawLine(r_, dx + 4, dy + 4, dx + dw - 5, dy + dh - 5);
            SDL_RenderDrawLine(r_, dx + 5, dy + 4, dx + dw - 4, dy + dh - 5);
            SDL_RenderDrawLine(r_, dx + dw - 5, dy + 4, dx + 4, dy + dh - 5);
            SDL_RenderDrawLine(r_, dx + dw - 4, dy + 4, dx + 5, dy + dh - 5);
        }

        // Rarity-colored border around every visible Joker for quick visual identification
        const RarityStyle rs = getRarityStyle(def.rarity);
        SDL_SetRenderDrawColor(r_, rs.border.r, rs.border.g, rs.border.b, isInactive ? 140 : 245);
        SDL_Rect rbInner{dx, dy, dw, dh};
        SDL_RenderDrawRect(r_, &rbInner);
        if (!glow && !focused) {
            SDL_SetRenderDrawColor(r_, rs.fill.r, rs.fill.g, rs.fill.b, isInactive ? 120 : 210);
            SDL_Rect rbOuter{dx - 1, dy - 1, dw + 2, dh + 2};
            SDL_RenderDrawRect(r_, &rbOuter);
        }
    }

    if (glow || focused) {
        SDL_Color c = glow ? SDL_Color{255, 110, 90, 255} : kColGold;
        SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, 255);
        SDL_Rect r1{dx - 1, dy - 1, dw + 2, dh + 2};
        SDL_Rect r2{dx - 2, dy - 2, dw + 4, dh + 4};
        SDL_RenderDrawRect(r_, &r1);
        SDL_RenderDrawRect(r_, &r2);
    }
}

void GameRenderer::drawConsumableSprite(ConsumableId id, int x, int y, bool focused, bool negative) {
    const ConsumableDef& def = getConsumableDef(id);
    SDL_Rect shadow{x + 2, y + 3, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 105);
    SDL_RenderFillRect(r_, &shadow);

    if (SDL_Texture* tex = assets_.tarots()) {
        SDL_Rect src{def.spriteCol * kCardW, def.spriteRow * kCardH, kCardW, kCardH};
        SDL_Rect dst{x, y, kCardW, kCardH};
        SDL_RenderCopy(r_, tex, &src, &dst);
    }

    // The Soul floating crystal overlay (enhancers.png col 0 row 1)
    if (id == ConsumableId::TheSoul) {
        if (SDL_Texture* enh = assets_.enhancers()) {
            const int floatY = static_cast<int>(std::sin(frameTime_ * 3.4f) * 2.0f);
            SDL_Rect sSrc{0 * kCardW, 1 * kCardH, kCardW, kCardH};
            SDL_Rect sDst{x, y + floatY, kCardW, kCardH};
            SDL_RenderCopy(r_, enh, &sSrc, &sDst);
        }
    }

    if (negative) {
        drawEditionOverlay(Edition::Negative, x, y);
    }

    if (focused) {
        SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
        SDL_Rect r1{x - 1, y - 1, kCardW + 2, kCardH + 2};
        SDL_Rect r2{x - 2, y - 2, kCardW + 4, kCardH + 4};
        SDL_RenderDrawRect(r_, &r1);
        SDL_RenderDrawRect(r_, &r2);
    }
}

void GameRenderer::drawVoucherSprite(VoucherId id, int x, int y, bool focused) {
    const VoucherDef& def = getVoucherDef(id);
    SDL_Rect shadow{x + 2, y + 3, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 105);
    SDL_RenderFillRect(r_, &shadow);

    if (SDL_Texture* tex = assets_.vouchers()) {
        SDL_Rect src{def.spriteCol * kCardW, def.spriteRow * kCardH, kCardW, kCardH};
        SDL_Rect dst{x, y, kCardW, kCardH};
        SDL_RenderCopy(r_, tex, &src, &dst);
    } else {
        drawPanel(x, y, kCardW, kCardH, {118, 62, 138, 255}, kColGold);
        assets_.drawText("V", x + kCardW / 2, y + 16, kColGold, FontSize::Medium, true);
    }

    if (focused) {
        SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
        SDL_Rect r1{x - 1, y - 1, kCardW + 2, kCardH + 2};
        SDL_Rect r2{x - 2, y - 2, kCardW + 4, kCardH + 4};
        SDL_RenderDrawRect(r_, &r1);
        SDL_RenderDrawRect(r_, &r2);
    }
}

void GameRenderer::drawBoosterSprite(BoosterPackType type, int x, int y, bool focused) {
    const BoosterPackDef& def = getBoosterPackDef(type);
    SDL_Rect shadow{x + 2, y + 3, kCardW, kCardH};
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 105);
    SDL_RenderFillRect(r_, &shadow);

    if (SDL_Texture* tex = assets_.boosters()) {
        SDL_Rect src{def.spriteCol * kCardW, def.spriteRow * kCardH, kCardW, kCardH};
        SDL_Rect dst{x, y, kCardW, kCardH};
        SDL_RenderCopy(r_, tex, &src, &dst);
    } else {
        drawPanel(x, y, kCardW, kCardH, {44, 72, 138, 255}, kColGold);
        assets_.drawText("PK", x + kCardW / 2, y + 16, kColWhite, FontSize::Small, true);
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
        if (SDL_Texture* sign = assets_.shopSign()) {
            const int frame = static_cast<int>(anim.time() * 4.0f) % 4;
            SDL_Rect sSrc{frame * 64, 0, 64, 32};
            SDL_Rect sDst{30, 10, 64, 32};
            SDL_RenderCopy(r_, sign, &sSrc, &sDst);
            assets_.drawText(locDeckName(game.deckType()), 62, 44, kColGold, FontSize::Tiny, true);
        } else {
            assets_.drawText("BALATRO SHOP", 62, 12, kColGold, FontSize::Small, true);
            assets_.drawText(locDeckName(game.deckType()), 62, 44, kColMuted, FontSize::Tiny, true);
        }
    } else if (game.phase() == GamePhase::BlindSelect) {
        assets_.drawText(tr("ui.choose_blind", "CHOOSE BLIND"), 62, 12, kColGold, FontSize::Small, true);
        assets_.drawText(locDeckName(game.deckType()), 62, 28, kColWhite, FontSize::Tiny, true);
        assets_.drawText(std::string(tr("ui.ante", "Ante")) + " " + std::to_string(game.ante()) + "/8", 62, 42, kColMuted, FontSize::Tiny, true);
    } else {
        assets_.drawText(locBlindName(game.blindInfo()), 62, 10, kColWhite, FontSize::Small, true);
        if (SDL_Texture* bChips = assets_.blindChips()) {
            const int idx = game.blindInfo().chipIconIndex;
            SDL_Rect src{(idx % 8) * 24, (idx / 8) * 24, 24, 24};
            SDL_Rect dst{12, 25, 24, 24};
            SDL_RenderCopy(r_, bChips, &src, &dst);
        }
        assets_.drawText(tr("ui.score_at_least", "Score at least"), 40, 24, {225, 232, 238, 255}, FontSize::Tiny, false);
        const std::string tgtStr = formatCompactNum(game.blindInfo().targetScore);
        assets_.drawText(tgtStr, 40, 36, kColGold, tgtStr.size() > 6 ? FontSize::Small : FontSize::Medium, false);
    }

    drawPanel(8, 64, 108, 38, kColSubPanel, kColBorder);
    assets_.drawText(tr("ui.round_score", "Round score"), 62, 66, kColMuted, FontSize::Tiny, true);
    const int64_t shownScore = anim.isScoring() ? anim.displayedRoundScore() : game.roundScore();
    const std::string scoreStr = formatCompactNum(shownScore);
    assets_.drawText(scoreStr, 62, 76, kColWhite, scoreStr.size() > 7 ? FontSize::Small : FontSize::Medium, true);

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
        handName = locHandName(anim.activeBreakdown().eval.type);
        handLvl = anim.activeBreakdown().handLevel;
        chipsVal = anim.displayedChips();
        multVal = anim.displayedMult();
    } else if (game.phase() == GamePhase::Playing) {
        ScoreBreakdown preview = game.previewSelectedScore();
        if (preview.eval.type != HandType::None) {
            handName = locHandName(preview.eval.type);
            handLvl = preview.handLevel;
            chipsVal = preview.baseChips;
            multVal = preview.baseMult;
        }
    }

    if (!handName.empty()) {
        assets_.drawText(handName, 62, 109, kColWhite, FontSize::Small, true);
        assets_.drawText("lvl." + std::to_string(handLvl), 62, 121, kColGold, FontSize::Tiny, true);
    } else {
        const char* idleText = (game.phase() == GamePhase::Shop) ? tr("ui.shop_open", "Shop Open")
                             : (game.phase() == GamePhase::BlindSelect) ? tr("ui.choose_blind", "Choose Blind")
                             : tr("ui.select_cards", "Select cards");
        assets_.drawText(idleText, 62, 114, kColMuted, FontSize::Small, true);
    }

    const int cPop = static_cast<int>(anim.chipsPulse() * 3.0f);
    const int mPop = static_cast<int>(anim.multPulse() * 3.0f);
    drawPanel(12 - cPop, 134 - cPop, 44 + cPop * 2, 24 + cPop * 2, {28, 106, 212, 255}, {126, 194, 255, 255});
    drawPanel(68 - mPop, 134 - mPop, 44 + mPop * 2, 24 + mPop * 2, {206, 52, 46, 255}, {255, 136, 128, 255});
    const std::string cStr = formatCompactNum(chipsVal);
    const std::string mStr = formatCompactNum(multVal);
    assets_.drawText(cStr, 34, 138 - cPop / 2 + (cStr.size() > 4 ? 2 : 0), kColWhite,
                     cStr.size() > 4 ? FontSize::Tiny : FontSize::Medium, true);
    assets_.drawText("X", 62, 138, kColRed, FontSize::Medium, true);
    assets_.drawText(mStr, 90, 138 - mPop / 2 + (mStr.size() > 4 ? 2 : 0), kColWhite,
                     mStr.size() > 4 ? FontSize::Tiny : FontSize::Medium, true);

    drawPanel(8, 170, 52, 34, kColSubPanel, kColBorder);
    assets_.drawText(tr("ui.hands", "Hands"), 34, 172, kColMuted, FontSize::Tiny, true);
    assets_.drawText(std::to_string(game.handsLeft()), 34, 184, kColBlue, FontSize::Medium, true);

    drawPanel(64, 170, 52, 34, kColSubPanel, kColBorder);
    assets_.drawText(tr("ui.discards", "Discards"), 90, 172, kColMuted, FontSize::Tiny, true);
    assets_.drawText(std::to_string(game.discardsLeft()), 90, 184, kColRed, FontSize::Medium, true);

    drawPanel(8, 208, 108, 26, kColSubPanel, {214, 168, 52, 255});
    assets_.drawText("$" + std::to_string(anim.displayedMoney(game.money())), 62, 213, kColGold, FontSize::Medium, true);

    drawPanel(8, 238, 52, 26, kColSubPanel, kColBorder);
    assets_.drawText(tr("ui.ante", "Ante"), 34, 240, kColMuted, FontSize::Tiny, true);
    const std::string anteStr = game.endlessMode() ? (std::to_string(game.ante()) + "+")
                                                   : (std::to_string(game.ante()) + "/8");
    assets_.drawText(anteStr, 34, 250, kColGold, FontSize::Small, true);

    drawPanel(64, 238, 52, 26, kColSubPanel, kColBorder);
    assets_.drawText(tr("ui.round", "Round"), 90, 240, kColMuted, FontSize::Tiny, true);
    assets_.drawText(std::to_string(game.roundNumber()), 90, 250, kColWhite, FontSize::Small, true);
}

void GameRenderer::drawJokerAndConsumableTrays(const GameState& game, const UIAnimator& anim,
                                               FocusZone focusZone, int cursorIdx, bool traySelected) {
    const SDL_Color jBorder = (focusZone == FocusZone::Jokers) ? kColGold : SDL_Color{46, 114, 84, 255};
    drawPanel(128, 8, 234, 58, {16, 56, 40, 210}, jBorder);
    const int jMax = game.maxJokerSlots();
    const int jCount = static_cast<int>(game.jokers().size());
    const int jSlots = std::max(1, std::max(jMax, jCount));
    const int jStartX = (jSlots <= 5) ? 136 : 134;
    const int jStep = (jSlots <= 5) ? 44 : std::max(8, (222 - kCardW) / (jSlots - 1));
    const bool amberAcorn = (game.phase() == GamePhase::Playing &&
                             game.blindInfo().bossEffect == BossEffect::AmberAcorn);
    Edition focusEd = Edition::Base;
    int focusEdX = 0, focusEdY = 0;
    for (int i = 0; i < jSlots; ++i) {
        const int sx = jStartX + i * jStep;
        const int sy = 11;
        if (jSlots <= 5 || i >= jCount) {
            drawPanel(sx, sy, kCardW, kCardH, {12, 42, 30, 170}, {38, 92, 68, 190});
        }
        if (i < jCount) {
            const bool focused = (focusZone == FocusZone::Jokers && i == cursorIdx && !anim.isScoring());
            if (focused && traySelected) continue; // Drawn on top in drawTraySelectionPopup
            const float jp = anim.jokerPop(i);
            const int hoverBob = focused ? static_cast<int>(3.5f + std::sin(anim.time() * 6.0f) * 1.4f) : 0;
            const int lift = static_cast<int>(jp * 7.0f) + hoverBob;
            const bool disabled = (game.phase() == GamePhase::Playing && game.disabledJokerIndex() == i);
            const auto& ji = game.jokers()[i];
            drawJokerSprite(ji.id, sx, sy - lift, focused, jp > 0.15f,
                            ji.edition, disabled, amberAcorn, game.deckType(),
                            ji.eternal, ji.perishableRounds, ji.rental);
            if (focused && !amberAcorn && ji.edition != Edition::Base) {
                focusEd = ji.edition;
                focusEdX = sx;
                focusEdY = sy - lift;
            }
        }
    }
    assets_.drawText(std::string(tr("ui.jokers", "JOKERS")) + " " + std::to_string(jCount) + "/" + std::to_string(jMax),
                     245, 57, {150, 206, 176, 255}, FontSize::Tiny, true, false);

    const SDL_Color cBorder = (focusZone == FocusZone::Consumables) ? kColGold : SDL_Color{46, 114, 84, 255};
    drawPanel(368, 8, 104, 58, {16, 56, 40, 210}, cBorder);
    const int cMax = game.maxConsumableSlots();
    const int cCount = static_cast<int>(game.consumables().size());
    const int cSlots = std::max(1, std::max(cMax, cCount));
    const int cStartX = (cSlots <= 2) ? 379 : 374;
    const int cStep = (cSlots <= 2) ? 44 : std::max(6, (92 - kCardW) / (cSlots - 1));
    for (int i = 0; i < cSlots; ++i) {
        const int sx = cStartX + i * cStep;
        const int sy = 11;
        if (cSlots <= 2 || i >= cCount) {
            drawPanel(sx, sy, kCardW, kCardH, {12, 42, 30, 170}, {38, 92, 68, 190});
        }
        if (i < cCount) {
            const bool focused = (focusZone == FocusZone::Consumables && i == cursorIdx && !anim.isScoring());
            if (focused && traySelected) continue; // Drawn on top in drawTraySelectionPopup
            const int hoverBob = focused ? static_cast<int>(3.5f + std::sin(anim.time() * 6.0f) * 1.4f) : 0;
            const bool isNeg = game.isConsumableNegative(i);
            drawConsumableSprite(game.consumables()[i], sx, sy - hoverBob, focused, isNeg);
            if (focused && isNeg) {
                focusEd = Edition::Negative;
                focusEdX = sx;
                focusEdY = sy - hoverBob;
            }
        }
    }
    assets_.drawText(std::string(tr("ui.items", "ITEMS")) + " " + std::to_string(cCount) + "/" + std::to_string(cMax),
                     420, 57, {150, 206, 176, 255}, FontSize::Tiny, true, false);

    // Draw focused Edition side-box AFTER both trays so ITEMS never covers Joker 4's box
    if (focusEd != Edition::Base) {
        drawEditionSideBox(focusEd, focusEdX, focusEdY, false);
    }
}

void GameRenderer::drawTraySelectionPopup(const GameState& game, const UIAnimator& anim,
                                          FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby) {
    if (!lobby.traySelected || anim.isScoring()) return;

    const int bob = static_cast<int>(std::sin(anim.time() * 7.5f) * 1.5f);
    if (focusZone == FocusZone::Jokers) {
        const int jMax = game.maxJokerSlots();
        const int jCount = static_cast<int>(game.jokers().size());
        if (cursorIdx < 0 || cursorIdx >= jCount) return;
        const int jSlots = std::max(1, std::max(jMax, jCount));
        const int jStartX = (jSlots <= 5) ? 136 : 134;
        const int jStep = (jSlots <= 5) ? 44 : std::max(8, (222 - kCardW) / (jSlots - 1));
        const int sx = jStartX + cursorIdx * jStep;
        const int cy = 4 + bob;
        const bool amberAcorn = (game.phase() == GamePhase::Playing &&
                                 game.blindInfo().bossEffect == BossEffect::AmberAcorn);
        const bool disabled = (game.phase() == GamePhase::Playing && game.disabledJokerIndex() == cursorIdx);
        const auto& ji = game.jokers()[cursorIdx];

        // Selected glow frame + Joker sprite on top
        SDL_Rect glow{sx - 2, cy - 2, kCardW + 4, kCardH + 4};
        SDL_SetRenderDrawColor(r_, 110, 224, 255, 255);
        SDL_RenderDrawRect(r_, &glow);
        drawJokerSprite(ji.id, sx, cy, true, true,
                        ji.edition, disabled, amberAcorn, game.deckType(),
                        ji.eternal, ji.perishableRounds, ji.rental);

        if (jCount > 1) {
            if (cursorIdx > 0) assets_.drawText("<", sx - 6, cy + 18, kColGold, FontSize::Small, true);
            if (cursorIdx + 1 < jCount) assets_.drawText(">", sx + kCardW + 6, cy + 18, kColGold, FontSize::Small, true);
        }

        // Side mini-menu for Joker: ONLY Circle to Sell!
        const int mw = 74;
        const int mh = 22;
        const int padSide = (jCount > 1 && cursorIdx + 1 < jCount) ? 10 : 4;
        const bool sellOnRight = (sx + kCardW + padSide + mw <= 476);
        const int mx = sellOnRight ? (sx + kCardW + padSide) : (sx - mw - 4);
        const int my = cy + (kCardH - mh) / 2;

        drawPanel(mx - 2, my - 2, mw + 4, mh + 4, {16, 22, 28, 240}, kColGold);
        if (ji.eternal) {
            drawIconButton(mx, my, mw, mh, {48, 54, 62, 245}, kColBorder,
                           BtnIcon::Circle, tr("ui.eternal", "ETERNAL"), kColMuted, FontSize::Tiny);
        } else {
            drawIconButton(mx, my, mw, mh, {42, 148, 84, 255}, {132, 236, 174, 255},
                           BtnIcon::Circle, std::string(tr("ui.sell", "SELL")) + " $" + std::to_string(ji.sellValue()), kColWhite, FontSize::Tiny);
        }
        if (!amberAcorn && ji.edition != Edition::Base) {
            const bool noRoomOnLeft = sellOnRight && (sx - 58 < 126);
            drawEditionSideBox(ji.edition, sx, cy, sellOnRight, noRoomOnLeft);
        }
    } else if (focusZone == FocusZone::Consumables) {
        const int cMax = game.maxConsumableSlots();
        const int cCount = static_cast<int>(game.consumables().size());
        if (cursorIdx < 0 || cursorIdx >= cCount) return;
        const int cSlots = std::max(1, std::max(cMax, cCount));
        const int cStartX = (cSlots <= 2) ? 379 : 374;
        const int cStep = (cSlots <= 2) ? 44 : std::max(6, (92 - kCardW) / (cSlots - 1));
        const int sx = cStartX + cursorIdx * cStep;
        const int cy = 4 + bob;

        SDL_Rect glow{sx - 2, cy - 2, kCardW + 4, kCardH + 4};
        SDL_SetRenderDrawColor(r_, 110, 224, 255, 255);
        SDL_RenderDrawRect(r_, &glow);
        drawConsumableSprite(game.consumables()[cursorIdx], sx, cy, true, game.isConsumableNegative(cursorIdx));

        if (cCount > 1) {
            if (cursorIdx > 0) assets_.drawText("<", sx - 6, cy + 18, kColGold, FontSize::Small, true);
            if (cursorIdx + 1 < cCount) assets_.drawText(">", sx + kCardW + 6, cy + 18, kColGold, FontSize::Small, true);
        }

        // Side mini-menu for Tarot/Planet/Spectral: Cross = USE, Circle = SELL!
        const int mw = 74;
        const int mh = 44;
        const int padLeft = (cCount > 1 && cursorIdx > 0) ? 10 : 4;
        const int mx = (sx + kCardW + 4 + mw <= 476) ? (sx + kCardW + 4) : (sx - mw - padLeft);
        const int my = std::max(4, cy + (kCardH - mh) / 2);
        const bool canUse = game.canUseConsumable(cursorIdx);

        drawPanel(mx - 2, my - 2, mw + 4, mh + 4, {16, 22, 28, 244}, kColGold);
        drawIconButton(mx, my, mw, 20,
                       canUse ? SDL_Color{214, 62, 50, 255} : SDL_Color{46, 52, 60, 240},
                       canUse ? SDL_Color{255, 154, 144, 255} : kColBorder,
                       BtnIcon::Cross, tr("ui.use", "USE"),
                       canUse ? kColWhite : kColMuted, FontSize::Tiny);
        drawIconButton(mx, my + 24, mw, 20,
                       {42, 148, 84, 255}, {132, 236, 174, 255},
                       BtnIcon::Circle, std::string(tr("ui.sell", "SELL")) + " $1", kColWhite, FontSize::Tiny);
    }
}

void GameRenderer::drawScoringArea(const UIAnimator& anim) {
    if (anim.isDiscarding()) {
        const auto& dCards = anim.discardingCards();
        const auto& dVis = anim.discardingVisuals();
        for (size_t i = 0; i < dCards.size() && i < dVis.size(); ++i) {
            drawCard(dCards[i], static_cast<int>(dVis[i].x), static_cast<int>(dVis[i].y),
                     false, true, false);
        }
    }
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
        SDL_Color bg = p.isGold ? SDL_Color{154, 112, 20, 238}
                                : (p.isMult ? SDL_Color{206, 52, 46, 235} : SDL_Color{28, 106, 212, 235});
        SDL_Color bd = p.isGold ? kColGold
                                : (p.isMult ? SDL_Color{255, 150, 140, 255} : SDL_Color{140, 206, 255, 255});
        const int pw = std::max(30, static_cast<int>(p.text.size()) * 7 + 8);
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

void GameRenderer::drawHandArea(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx, bool handMoveMode) {
    const SDL_Color hBorder = (focusZone == FocusZone::Hand)
                                  ? (handMoveMode ? SDL_Color{110, 224, 255, 255} : SDL_Color{76, 156, 114, 220})
                                  : SDL_Color{42, 106, 78, 180};
    drawPanel(128, 166, 296, 76, {16, 56, 40, 140}, hBorder);

    const auto& hand = game.hand();
    const bool showFocus = (game.phase() == GamePhase::Playing && focusZone == FocusZone::Hand && !anim.isScoring());

    const bool ceruleanBell = (game.blindInfo().bossEffect == BossEffect::CeruleanBell);
    const bool deathPreview = (game.phase() == GamePhase::Playing &&
                               focusZone == FocusZone::Consumables &&
                               cursorIdx >= 0 && cursorIdx < static_cast<int>(game.consumables().size()) &&
                               game.consumables()[cursorIdx] == ConsumableId::Death &&
                               game.selectedCount() == 2);
    int deathLeftIdx = -1, deathRightIdx = -1;
    if (deathPreview) {
        for (int i = 0; i < static_cast<int>(hand.size()); ++i) {
            if (hand[i].selected) {
                if (deathLeftIdx < 0) deathLeftIdx = i;
                else { deathRightIdx = i; break; }
            }
        }
    }
    Edition handFocusEd = Edition::Base;
    int handFocusEdX = 0, handFocusEdY = 0;
    int moveCardX = -1, moveCardY = -1;
    for (int i = 0; i < static_cast<int>(hand.size()); ++i) {
        const Card& c = hand[i];
        if (anim.isCardHidden(c.id)) continue;
        const CardVisual* v = anim.getHandVisual(c.id);
        const int popLift = v ? static_cast<int>(v->pop * 12.0f) : 0;
        const bool isMovingThis = (showFocus && handMoveMode && i == cursorIdx);
        const bool heldGlow = (v && (v->pop > 0.20f)) || isMovingThis;
        int cx = v ? static_cast<int>(v->x) : (136 + i * 36);
        int cy = (v ? static_cast<int>(v->y) : 186) - popLift - (isMovingThis ? 6 : 0);
        const bool locked = ceruleanBell && (c.id == game.forcedSelectedCardId());
        drawCard(c, cx, cy, showFocus && i == cursorIdx, false, heldGlow, game.deckType(), locked);
        if (deathPreview && (i == deathLeftIdx || i == deathRightIdx)) {
            const bool isLeft = (i == deathLeftIdx);
            drawPanel(cx - 2, cy - 11, kCardW + 4, 11,
                      isLeft ? SDL_Color{186, 46, 56, 245} : SDL_Color{34, 140, 82, 245},
                      isLeft ? SDL_Color{255, 168, 160, 255} : SDL_Color{140, 242, 180, 255});
            assets_.drawText(isLeft ? "<-COPY" : "KEEP", cx + kCardW / 2, cy - 10, kColWhite, FontSize::Micro, true, false);
        }
        if (isMovingThis) {
            moveCardX = cx;
            moveCardY = cy;
        }
        if (showFocus && i == cursorIdx && !c.faceDown && c.edition != Edition::Base) {
            handFocusEd = c.edition;
            handFocusEdX = cx;
            handFocusEdY = cy;
        }
    }
    if (moveCardX >= 0) {
        SDL_Rect g{moveCardX - 2, moveCardY - 2, kCardW + 4, kCardH + 4};
        SDL_SetRenderDrawColor(r_, 110, 224, 255, 255);
        SDL_RenderDrawRect(r_, &g);
        if (cursorIdx > 0) {
            assets_.drawText("<", moveCardX - 7, moveCardY + 18, kColGold, FontSize::Small, true);
        }
        if (cursorIdx + 1 < static_cast<int>(hand.size())) {
            assets_.drawText(">", moveCardX + kCardW + 7, moveCardY + 18, kColGold, FontSize::Small, true);
        }
    }
    if (handFocusEd != Edition::Base) {
        drawEditionSideBox(handFocusEd, handFocusEdX, handFocusEdY, false);
    }

    if (showFocus && cursorIdx >= 0 && cursorIdx < static_cast<int>(hand.size())) {
        const Card& fc = hand[cursorIdx];
        if (!fc.faceDown &&
            (fc.enhancement != Enhancement::None || fc.edition != Edition::Base ||
             fc.seal != Seal::None || fc.bonusChips > 0)) {
            std::string info;
            switch (fc.enhancement) {
                case Enhancement::Bonus: info = "Bonus (+30C)"; break;
                case Enhancement::Mult:  info = "Mult (+4M)"; break;
                case Enhancement::Wild:  info = "Wild (Any Suit)"; break;
                case Enhancement::Glass: info = "Glass (X2M, 1/4 break)"; break;
                case Enhancement::Steel: info = "Steel (X1.5M held)"; break;
                case Enhancement::Stone: info = "Stone (+50C)"; break;
                case Enhancement::Gold:  info = "Gold (+$3 held)"; break;
                case Enhancement::Lucky: info = "Lucky (1/5 +20M, 1/15 +$20)"; break;
                default: break;
            }
            if (fc.edition != Edition::Base) {
                if (!info.empty()) info += " | ";
                switch (fc.edition) {
                    case Edition::Foil:        info += "Foil (+50C)"; break;
                    case Edition::Holographic: info += "Holo (+10M)"; break;
                    case Edition::Polychrome:  info += "Poly (X1.5M)"; break;
                    default: break;
                }
            }
            if (fc.seal != Seal::None) {
                if (!info.empty()) info += " | ";
                switch (fc.seal) {
                    case Seal::Gold:   info += "Gold Seal (+$3)"; break;
                    case Seal::Red:    info += "Red Seal (Retrig)"; break;
                    case Seal::Blue:   info += "Blue Seal (Planet)"; break;
                    case Seal::Purple: info += "Purple Seal (Tarot)"; break;
                    default: break;
                }
            }
            if (fc.bonusChips > 0) {
                if (!info.empty()) info += " | ";
                info += "+" + std::to_string(fc.bonusChips) + "C";
            }
            if (!info.empty()) {
                drawPanel(128, 134, 296, 16, {18, 24, 32, 232}, kColGold);
                assets_.drawText(info, 276, 137, kColGold, FontSize::Micro, true, false);
            }
        }
    }

    if (game.phase() == GamePhase::Playing && !anim.isScoring()) {
        if (showFocus && handMoveMode) {
            assets_.drawText(tr("ui.hint_move_card", "MOVE CARD: L/R Move  |  DOWN/CROSS Place"),
                             276, 152, {110, 224, 255, 255}, FontSize::Tiny, true);
        } else if (game.selectedCount() > 0) {
            assets_.drawText(std::string(tr("ui.select", "Select")) + ": " + std::to_string(game.selectedCount()) + "/5  |  " + tr("ui.move_card", "MOVE"),
                             276, 152, kColGold, FontSize::Tiny, true);
        } else if (showFocus && hand.size() > 1) {
            assets_.drawText(tr("ui.hint_select_move", "CROSS: Select  |  DOWN: Move Card"),
                             276, 152, kColMuted, FontSize::Micro, true);
        }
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
    const int shx = anim.shakeX();
    const int shy = anim.shakeY();
    drawPanel(128 + shx, 70 + shy, 344, 174, {24, 30, 38, 240}, {214, 140, 56, 255});

    // Top row: Shop offers (Jokers, Planets, Tarots)
    const auto& offers = game.shopOffers();
    const int nOffers = static_cast<int>(offers.size());
    const int shopStartX = (nOffers <= 4) ? 152 : ((nOffers == 5) ? 142 : 136);
    const int shopStep = (nOffers <= 4) ? 78 : std::max(44, (324 - kCardW) / std::max(1, nOffers - 1));
    Edition shopFocusEd = Edition::Base;
    int shopFocusEdX = 0, shopFocusEdY = 0;
    for (int i = 0; i < nOffers; ++i) {
        const ShopOffer& offer = offers[i];
        const bool focused = (focusZone == FocusZone::Shop && i == cursorIdx);
        const int hoverBob = focused ? static_cast<int>(4.0f + std::sin(anim.time() * 6.0f) * 1.6f) : 0;
        const int sx = shopStartX + i * shopStep + shx;
        const int sy = 88 + shy;

        if (offer.sold) {
            drawPanel(sx, sy - 13, kCardW, 12, {36, 40, 46, 220}, kColBorder);
            assets_.drawText(tr("ui.sold", "SOLD"), sx + kCardW / 2, sy - 13, kColMuted, FontSize::Tiny, true, false);
            drawPanel(sx, sy, kCardW, kCardH, {18, 22, 28, 180}, {46, 54, 62, 180});
        } else {
            const bool canAfford = (game.money() - offer.price >= game.minAllowedMoney());
            drawPanel(sx, sy - 13, kCardW, 12,
                      canAfford ? SDL_Color{34, 78, 44, 240} : SDL_Color{82, 30, 32, 240},
                      canAfford ? kColGold : kColRed);
            assets_.drawText("$" + std::to_string(offer.price), sx + kCardW / 2, sy - 13,
                             canAfford ? kColGold : kColRed, FontSize::Tiny, true, false);

            if (offer.type == ShopOffer::Type::Joker) {
                drawJokerSprite(offer.jokerId, sx, sy - hoverBob, focused, false, offer.edition,
                                false, false, game.deckType(),
                                offer.eternal, offer.perishable ? 5 : -1, offer.rental);
                if (focused && offer.edition != Edition::Base) {
                    shopFocusEd = offer.edition;
                    shopFocusEdX = sx;
                    shopFocusEdY = sy - hoverBob;
                }
            } else {
                drawConsumableSprite(offer.consumableId, sx, sy - hoverBob, focused);
                if (focused && game.canBuyAndUseShopOffer(i)) {
                    drawPanel(sx - 4, sy + kCardH - 9 - hoverBob, kCardW + 8, 11, {206, 56, 48, 245}, kColGold);
                    assets_.drawText("R:USE", sx + kCardW / 2, sy + kCardH - 8 - hoverBob, kColWhite, FontSize::Micro, true, false);
                }
            }
        }
    }
    if (shopFocusEd != Edition::Base) {
        drawEditionSideBox(shopFocusEd, shopFocusEdX, shopFocusEdY, false);
    }

    // Bottom row: Left = Ante Voucher, Right = 2 Booster Packs
    assets_.drawText(tr("ui.voucher", "VOUCHER"), 174 + shx, 141 + shy, kColMuted, FontSize::Tiny, true, false);
    assets_.drawText(tr("ui.booster_packs", "BOOSTER PACKS"), 364 + shx, 141 + shy, kColMuted, FontSize::Tiny, true, false);

    // Voucher slot (ShopExtras index 0)
    {
        const int vx = 156 + shx;
        const int vy = 155 + shy;
        const bool focused = (focusZone == FocusZone::ShopExtras && cursorIdx == 0);
        const int hoverBob = focused ? static_cast<int>(4.0f + std::sin(anim.time() * 6.0f) * 1.6f) : 0;
        if (!game.hasShopVoucher() || game.shopVoucherSold()) {
            drawPanel(vx, vy, kCardW, kCardH, {18, 22, 28, 180}, focused ? kColGold : SDL_Color{46, 54, 62, 180});
            assets_.drawText(tr("ui.sold", "SOLD"), vx + kCardW / 2, vy + 18, kColMuted, FontSize::Tiny, true, false);
        } else {
            const int vPrice = game.shopVoucherPrice();
            const bool canAfford = (game.money() - vPrice >= game.minAllowedMoney());
            drawPanel(vx + kCardW + 4, vy + 14, 34, 16,
                      canAfford ? SDL_Color{34, 78, 44, 240} : SDL_Color{82, 30, 32, 240},
                      canAfford ? kColGold : kColRed);
            assets_.drawText("$" + std::to_string(vPrice), vx + kCardW + 21, vy + 17,
                             canAfford ? kColGold : kColRed, FontSize::Tiny, true, false);
            drawVoucherSprite(game.shopVoucherId(), vx, vy - hoverBob, focused);
        }
    }

    // 2 Booster Pack slots (ShopExtras indices 1, 2)
    const auto& packs = game.shopPacks();
    for (int i = 0; i < static_cast<int>(packs.size()) && i < 2; ++i) {
        const BoosterPackOffer& pk = packs[i];
        const int bx = 294 + i * 86 + shx;
        const int by = 155 + shy;
        const bool focused = (focusZone == FocusZone::ShopExtras && cursorIdx == i + 1);
        const int hoverBob = focused ? static_cast<int>(4.0f + std::sin(anim.time() * 6.0f) * 1.6f) : 0;
        if (pk.sold) {
            drawPanel(bx, by, kCardW, kCardH, {18, 22, 28, 180}, focused ? kColGold : SDL_Color{46, 54, 62, 180});
            assets_.drawText(tr("ui.open", "OPEN"), bx + kCardW / 2, by + 18, kColMuted, FontSize::Tiny, true, false);
        } else {
            const bool canAfford = (game.money() - pk.price >= game.minAllowedMoney());
            drawPanel(bx + kCardW + 4, by + 14, 30, 16,
                      canAfford ? SDL_Color{34, 78, 44, 240} : SDL_Color{82, 30, 32, 240},
                      canAfford ? kColGold : kColRed);
            assets_.drawText("$" + std::to_string(pk.price), bx + kCardW + 19, by + 17,
                             canAfford ? kColGold : kColRed, FontSize::Tiny, true, false);
            drawBoosterSprite(pk.type, bx, by - hoverBob, focused);
        }
    }

    drawTooltipBar(game, focusZone, cursorIdx);
}

void GameRenderer::drawBoosterPackView(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int trayCursor, bool handMoveMode) {
    const bool trayFocus = (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables);
    const bool handFocus = (focusZone == FocusZone::Hand && game.packHasHand());
    const int cursorIdx = (trayFocus || handFocus) ? -1 : trayCursor;
    const int shx = anim.shakeX();
    const int shy = anim.shakeY();
    const BoosterPackDef& pdef = getBoosterPackDef(game.activePackType());
    const bool hasHand = game.packHasHand();
    drawPanel(128 + shx, 70 + shy, 344, 174, {26, 22, 42, 245}, kColGold);

    // Phase A: Shaking & swelling Booster Pack burst animation
    if (anim.isPackBursting()) {
        const float u = std::clamp(anim.packAnimTimer() / 0.34f, 0.0f, 1.0f);
        const float scale = 1.0f + u * 0.55f;
        const int w = static_cast<int>(kCardW * scale);
        const int h = static_cast<int>(kCardH * scale);
        const int jitterX = static_cast<int>(std::sin(anim.packAnimTimer() * 88.0f) * (2.5f + u * 5.0f));
        const int jitterY = static_cast<int>(std::cos(anim.packAnimTimer() * 72.0f) * (1.5f + u * 3.0f));
        const int cx = 300 - w / 2 + jitterX + shx;
        const int cy = 148 - h / 2 + jitterY + shy;

        // Glowing aura behind bursting pack
        const Uint8 glowA = static_cast<Uint8>(80 + u * 160);
        SDL_Rect aura{cx - 6, cy - 6, w + 12, h + 12};
        SDL_SetRenderDrawColor(r_, 255, 215, 96, glowA);
        SDL_RenderFillRect(r_, &aura);

        if (SDL_Texture* tex = assets_.boosters()) {
            SDL_Rect src{pdef.spriteCol * kCardW, pdef.spriteRow * kCardH, kCardW, kCardH};
            SDL_Rect dst{cx, cy, w, h};
            SDL_RenderCopy(r_, tex, &src, &dst);
        }
        assets_.drawText(std::string(locPackName(game.activePackType())) + "...", 300, 82, kColGold, FontSize::Small, true);
        return;
    }

    assets_.drawText(std::string(locPackName(game.activePackType())) + "  -  " + std::to_string(game.packPicksRemaining()),
                     300 + shx, 74 + shy, kColGold, FontSize::Small, true);
    if (hasHand) {
        const char* hint = handFocus
            ? (handMoveMode ? "MOVE CARD: L/R Move  |  DOWN/CROSS: Place"
                            : "CROSS: Select  |  DOWN: Move Card  |  UP: Back to Pack")
            : (trayFocus ? "DOWN: Back to Pack"
                         : "DOWN: Select Hand cards  |  CROSS: Use Pack card  |  UP: Trays");
        assets_.drawText(hint, 300 + shx, 87 + shy, handMoveMode ? SDL_Color{110, 224, 255, 255} : kColMuted, FontSize::Micro, true);
    } else if (!game.jokers().empty() || !game.consumables().empty()) {
        assets_.drawText(trayFocus ? "DOWN: Back to pack  |  CROSS: Select card to Move / Use / Sell"
                                   : "UP: Manage Jokers / Items (move, use, or sell)",
                         300 + shx, 90 + shy, kColMuted, FontSize::Tiny, true);
    }

    const auto& choices = game.packChoices();
    const int n = static_cast<int>(choices.size());
    const int step = (n <= 3) ? 68 : 56;
    const int totalW = (n > 0) ? ((n - 1) * step + kCardW) : 0;
    const int startX = 300 - totalW / 2;
    const int targetY = hasHand ? 102 : 112;

    Edition packFocusEd = Edition::Base;
    int packFocusEdX = 0, packFocusEdY = 0;
    for (int i = 0; i < n; ++i) {
        const float rev = anim.packCardReveal(i);
        if (rev <= 0.01f) continue;

        const PackChoice& ch = choices[i];
        const bool focused = (i == cursorIdx);
        const int hoverBob = (focused && !ch.picked)
                                 ? static_cast<int>(5.0f + std::sin(anim.time() * 6.0f) * 1.8f)
                                 : 0;
        const int tx = startX + i * step;
        const int cx = static_cast<int>(282.0f + (static_cast<float>(tx) - 282.0f) * rev) + shx;
        const int cy = static_cast<int>(138.0f + (static_cast<float>(targetY) - 138.0f) * rev) - hoverBob + shy;

        if (ch.picked) {
            drawPanel(cx, cy, kCardW, kCardH, {18, 22, 28, 180}, {46, 54, 62, 180});
            assets_.drawText(tr("ui.taken", "TAKEN"), cx + kCardW / 2, cy + 18, kColMuted, FontSize::Tiny, true, false);
            continue;
        }
        if (ch.kind == PackChoice::Kind::Joker) {
            drawJokerSprite(ch.jokerId, cx, cy, focused, false, ch.edition,
                            false, false, game.deckType(),
                            ch.eternal, ch.perishable ? 5 : -1, ch.rental);
            if (focused && rev >= 0.95f && ch.edition != Edition::Base) {
                packFocusEd = ch.edition;
                packFocusEdX = cx;
                packFocusEdY = cy;
            }
        } else if (ch.kind == PackChoice::Kind::PlayingCard) {
            drawCard(ch.card, cx, cy, focused, false, false, game.deckType(), false);
            if (focused && rev >= 0.95f && ch.card.edition != Edition::Base) {
                packFocusEd = ch.card.edition;
                packFocusEdX = cx;
                packFocusEdY = cy;
            }
        } else {
            drawConsumableSprite(ch.consumableId, cx, cy, focused);
        }
    }
    if (packFocusEd != Edition::Base) {
        drawEditionSideBox(packFocusEd, packFocusEdX, packFocusEdY, false);
    }

    // Temporary hand for Arcana / Spectral Packs
    if (hasHand) {
        const auto& hand = game.hand();
        const int hn = static_cast<int>(hand.size());
        const bool packDeathPreview =
            (game.selectedCount() == 2) &&
            ((!trayFocus && !handFocus && cursorIdx >= 0 && cursorIdx < n &&
              !choices[cursorIdx].picked &&
              choices[cursorIdx].kind == PackChoice::Kind::Consumable &&
              choices[cursorIdx].consumableId == ConsumableId::Death) ||
             (focusZone == FocusZone::Consumables && trayCursor >= 0 &&
              trayCursor < static_cast<int>(game.consumables().size()) &&
              game.consumables()[trayCursor] == ConsumableId::Death));
        int dLeft = -1, dRight = -1;
        if (packDeathPreview) {
            for (int i = 0; i < hn; ++i) {
                if (hand[i].selected) {
                    if (dLeft < 0) dLeft = i;
                    else { dRight = i; break; }
                }
            }
        }
        const int hAreaW = 320;
        const int hSpacing = hn > 1 ? std::min(38, (hAreaW - kCardW) / (hn - 1)) : 0;
        const int hTotalW = (hn - 1) * hSpacing + kCardW;
        const int hStartX = 300 - hTotalW / 2 + shx;
        const int hBaseY = 190 + shy;
        for (int i = 0; i < hn; ++i) {
            const Card& hc = hand[i];
            const bool hFoc = (handFocus && i == trayCursor);
            const bool isMoving = (hFoc && handMoveMode);
            const int lift = (hc.selected ? 12 : 0) + (hFoc ? 4 : 0) + (isMoving ? 4 : 0);
            const int hx = hStartX + i * hSpacing;
            const int hy = hBaseY - lift;
            drawCard(hc, hx, hy, hFoc, false, isMoving, game.deckType(), false);
            if (packDeathPreview && (i == dLeft || i == dRight)) {
                const bool isLeft = (i == dLeft);
                drawPanel(hx - 2, hy - 11, kCardW + 4, 11,
                          isLeft ? SDL_Color{186, 46, 56, 245} : SDL_Color{34, 140, 82, 245},
                          isLeft ? SDL_Color{255, 168, 160, 255} : SDL_Color{140, 242, 180, 255});
                assets_.drawText(isLeft ? "<-COPY" : "KEEP", hx + kCardW / 2, hy - 10, kColWhite, FontSize::Micro, true, false);
            }
            if (isMoving) {
                SDL_Rect g{hx - 2, hy - 2, kCardW + 4, kCardH + 4};
                SDL_SetRenderDrawColor(r_, 110, 224, 255, 255);
                SDL_RenderDrawRect(r_, &g);
                if (i > 0) assets_.drawText("<", hx - 7, hy + 18, kColGold, FontSize::Small, true);
                if (i + 1 < hn) assets_.drawText(">", hx + kCardW + 7, hy + 18, kColGold, FontSize::Small, true);
            }
        }
    }

    // Focused choice tooltip (or owned Joker/Item tooltip when managing trays)
    if (trayFocus) {
        drawTooltipBar(game, focusZone, trayCursor);
        return;
    }
    std::string title;
    std::string desc;
    uint8_t jokerRarity = 0;
    if (handFocus) {
        if (trayCursor >= 0 && trayCursor < static_cast<int>(game.hand().size())) {
            const Card& hc = game.hand()[trayCursor];
            title = std::string(hc.rankName()) + " of " + hc.suitName() +
                    (hc.selected ? " [SELECTED]" : "") +
                    "  (" + std::to_string(game.selectedCount()) + " sel)";
            desc = "Press CROSS to toggle select, UP to return & use a pack card";
        }
    } else if (cursorIdx >= 0 && cursorIdx < n) {
        const PackChoice& ch = choices[cursorIdx];
        if (ch.picked) {
            title = "Already Taken";
            desc = "Pick another card or skip the pack";
        } else if (ch.kind == PackChoice::Kind::Joker) {
            const auto& d = getJokerDef(ch.jokerId);
            jokerRarity = d.rarity;
            title = std::string(locJokerName(ch.jokerId)) + editionTag(ch.edition);
            if (ch.eternal) title += " [Eternal]";
            if (ch.perishable) title += " [Perishable]";
            if (ch.rental) title += " [Rental -$3]";
            desc = locJokerDesc(ch.jokerId);
        } else if (ch.kind == PackChoice::Kind::PlayingCard) {
            title = std::string(ch.card.rankName()) + " of " + ch.card.suitName() + editionTag(ch.card.edition);
            static constexpr const char* kEnhNames[9] = {"", "Bonus", "Mult", "Wild", "Glass", "Steel", "Stone", "Gold", "Lucky"};
            static constexpr const char* kSealNames[5] = {"", "Gold Seal", "Red Seal", "Blue Seal", "Purple Seal"};
            desc = "Add permanently to Deck";
            if (ch.card.enhancement != Enhancement::None) desc += std::string("  [") + kEnhNames[static_cast<int>(ch.card.enhancement)] + "]";
            if (ch.card.seal != Seal::None) desc += std::string("  [") + kSealNames[static_cast<int>(ch.card.seal)] + "]";
        } else {
            const auto& d = getConsumableDef(ch.consumableId);
            const char* kTag = (d.kind == ConsumableKind::Planet) ? "[Planet] "
                             : (d.kind == ConsumableKind::Spectral ? "[Spectral] " : "[Tarot] ");
            title = std::string(kTag) + locConsName(ch.consumableId);
            desc = locConsDesc(ch.consumableId);
        }
    }
    if (!title.empty()) {
        const int ty = hasHand ? 154 : 192;
        const int th = hasHand ? 30 : 48;
        drawPanel(134 + shx, ty + shy, 332, th, {18, 22, 28, 242}, kColGold);
        if (jokerRarity > 0) {
            drawRarityBadge(jokerRarity, 140 + shx, ty + 4 + shy, false);
            assets_.drawText(title, 326 + shx, ty + 3 + shy, kColGold, FontSize::Small, true);
        } else {
            assets_.drawText(title, 300 + shx, ty + 2 + shy, kColGold, hasHand ? FontSize::Tiny : FontSize::Small, true);
        }
        if (!desc.empty()) {
            assets_.drawTextWrapped(desc, 300 + shx, ty + (hasHand ? 14 : 19) + shy, 316, kColWhite,
                                    hasHand ? FontSize::Micro : FontSize::Small, true, true, hasHand ? 1 : 2);
        }
    }
}

void GameRenderer::drawTooltipBar(const GameState& game, FocusZone focusZone, int cursorIdx) {
    std::string title;
    std::string desc;
    uint8_t jokerRarity = 0;

    if (focusZone == FocusZone::Shop && cursorIdx >= 0 && cursorIdx < static_cast<int>(game.shopOffers().size())) {
        const ShopOffer& offer = game.shopOffers()[cursorIdx];
        if (offer.sold) {
            title = tr("ui.sold_out", "Sold Out");
            desc = std::string(tr("ui.reroll", "Reroll")) + " ($" + std::to_string(game.rerollCost()) + ")";
        } else if (offer.type == ShopOffer::Type::Joker) {
            const auto& d = getJokerDef(offer.jokerId);
            jokerRarity = d.rarity;
            title = std::string(locJokerName(offer.jokerId)) + editionTag(offer.edition) +
                    " ($" + std::to_string(offer.price) + ")";
            desc = locJokerDesc(offer.jokerId);
            if (offer.eternal) desc += " [Eternal]";
            if (offer.perishable) desc += " [Perishable: 5/5]";
            if (offer.rental) desc += " [Rental -$3]";
        } else {
            const auto& d = getConsumableDef(offer.consumableId);
            const char* kTag = (d.kind == ConsumableKind::Planet) ? "[Planet] "
                             : (d.kind == ConsumableKind::Spectral ? "[Spectral] " : "[Tarot] ");
            title = std::string(kTag) + locConsName(offer.consumableId) + " ($" + std::to_string(offer.price) + ")";
            desc = locConsDesc(offer.consumableId);
        }
    } else if (focusZone == FocusZone::ShopExtras) {
        if (cursorIdx == 0) {
            if (!game.hasShopVoucher() || game.shopVoucherSold()) {
                title = tr("ui.sold_out", "Voucher Redeemed");
                desc = "";
            } else {
                title = std::string("[Voucher] ") + locVoucherName(game.shopVoucherId()) + " ($" + std::to_string(game.shopVoucherPrice()) + ")";
                desc = locVoucherDesc(game.shopVoucherId());
            }
        } else if (cursorIdx - 1 < static_cast<int>(game.shopPacks().size())) {
            const auto& pk = game.shopPacks()[cursorIdx - 1];
            if (pk.sold) {
                title = std::string(locPackName(pk.type)) + " (" + tr("ui.open", "OPEN") + ")";
                desc = "";
            } else {
                title = std::string("[Pack] ") + locPackName(pk.type) + " ($" + std::to_string(pk.price) + ")";
                desc = locPackDesc(pk.type);
            }
        }
    } else if (focusZone == FocusZone::Jokers && cursorIdx >= 0 && cursorIdx < static_cast<int>(game.jokers().size())) {
        const auto& j = game.jokers()[cursorIdx];
        if (game.phase() == GamePhase::Playing && game.blindInfo().bossEffect == BossEffect::AmberAcorn) {
            title = "???  (" + std::string(tr("ui.sell", "Sell")) + " +$" + std::to_string(j.sellValue()) + ")";
            desc = "Flipped & shuffled by Amber Acorn";
        } else {
            jokerRarity = j.def().rarity;
            const bool disabled = (game.phase() == GamePhase::Playing && game.disabledJokerIndex() == cursorIdx);
            title = std::string(locJokerName(j.id)) + editionTag(j.edition) +
                    (disabled ? " [DISABLED]" : "") +
                    "  (" + std::string(tr("ui.sell", "Sell")) + " +$" + std::to_string(j.sellValue()) + ")";
            desc = std::string(locJokerDesc(j.id)) + formatJokerScaling(j, &game);
        }
    } else if (focusZone == FocusZone::Consumables && cursorIdx >= 0 && cursorIdx < static_cast<int>(game.consumables().size())) {
        const ConsumableId cid = game.consumables()[cursorIdx];
        title = std::string(locConsName(cid)) + (game.isConsumableNegative(cursorIdx) ? " [Neg]" : "") +
                "  (" + std::string(tr("ui.sell", "Sell")) + " +$1)";
        desc = locConsDesc(cid);
    } else if (!game.lastMessage().empty()) {
        title = game.lastMessage();
    }

    if (title.empty()) return;

    const bool inShop = (game.phase() == GamePhase::Shop);
    const int ty = inShop ? 202 : 96;
    const int th = inShop ? 40 : 54;
    drawPanel(134, ty, 332, th, {18, 22, 28, 244}, kColGold);
    if (jokerRarity > 0) {
        drawRarityBadge(jokerRarity, 140, ty + 4, false);
        assets_.drawText(title, 326, ty + 3, kColGold, FontSize::Small, true);
    } else {
        assets_.drawText(title, 300, ty + 3, kColGold, FontSize::Small, true);
    }
    if (!desc.empty()) {
        assets_.drawTextWrapped(desc, 300, ty + 18, 318, kColWhite, FontSize::Small, true, true, inShop ? 2 : 3);
    }
}

void GameRenderer::drawActionBar(const GameState& game, const UIAnimator& anim,
                                 FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby) {
    const bool busy = anim.isScoring();
    if (game.phase() == GamePhase::RoundWon && !busy) {
        return;
    }

    if (lobby.handMoveMode && !busy &&
        (game.phase() == GamePhase::Playing || (game.phase() == GamePhase::BoosterPack && game.packHasHand()))) {
        drawIconButton(128, 248, 130, 20, {34, 96, 174, 255}, {126, 194, 255, 255},
                       BtnIcon::Left, tr("ui.move_card", "MOVE CARD"), kColWhite, FontSize::Tiny);
        drawIconButton(264, 248, 120, 20, {184, 128, 34, 255}, kColGold,
                       BtnIcon::Cross, tr("ui.place_card", "PLACE CARD"), kColWhite, FontSize::Tiny);
        drawIconButton(390, 248, 82, 20, {52, 60, 72, 235}, kColBorder,
                       BtnIcon::Down, tr("ui.done", "DONE"), kColWhite, FontSize::Tiny);
        return;
    }

    if (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables) {
        if (!lobby.traySelected) {
            drawIconButton(128, 248, 108, 20, {30, 108, 210, 255}, {126, 194, 255, 255},
                           BtnIcon::Cross, tr("ui.select", "SELECT"), kColWhite, FontSize::Tiny);
            drawIconButton(242, 248, 128, 20, {34, 42, 50, 220}, kColBorder,
                           BtnIcon::Down, tr("ui.back", "BACK"), kColWhite, FontSize::Tiny);
            drawIconButton(376, 248, 96, 20, {28, 34, 42, 220}, kColBorder,
                           BtnIcon::Circle, tr("ui.info", "INFO"), kColGold, FontSize::Tiny);
        } else if (focusZone == FocusZone::Jokers) {
            drawIconButton(128, 248, 108, 20, {34, 96, 174, 255}, {126, 194, 255, 255},
                           BtnIcon::Left, tr("ui.move_joker", "MOVE JOKER"), kColWhite, FontSize::Tiny);
            drawIconButton(242, 248, 110, 20, {184, 128, 34, 255}, kColGold,
                           BtnIcon::Cross, tr("ui.drop_joker", "DROP JOKER"), kColWhite, FontSize::Tiny);
            drawIconButton(358, 248, 114, 20, {42, 148, 84, 255}, {132, 236, 174, 255},
                           BtnIcon::Circle, tr("ui.sell_joker", "SELL JOKER"), kColWhite, FontSize::Tiny);
        } else {
            drawIconButton(128, 248, 84, 20, {34, 96, 174, 255}, {126, 194, 255, 255},
                           BtnIcon::Left, tr("ui.move", "MOVE"), kColWhite, FontSize::Tiny);
            drawIconButton(216, 248, 82, 20, {214, 62, 50, 255}, {255, 154, 144, 255},
                           BtnIcon::Cross, tr("ui.use", "USE"), kColWhite, FontSize::Tiny);
            drawIconButton(302, 248, 84, 20, {42, 148, 84, 255}, {132, 236, 174, 255},
                           BtnIcon::Circle, tr("ui.sell", "SELL"), kColWhite, FontSize::Tiny);
            drawIconButton(390, 248, 82, 20, {52, 60, 72, 235}, kColBorder,
                           BtnIcon::Triangle, tr("ui.drop", "DROP"), kColWhite, FontSize::Tiny);
        }
        return;
    }

    if (game.phase() == GamePhase::BoosterPack) {
        drawIconButton(128, 248, 120, 20, {30, 108, 210, 255}, {126, 194, 255, 255},
                       BtnIcon::Cross, tr("ui.pick_card", "PICK CARD"), kColWhite, FontSize::Tiny);

        drawIconButton(254, 248, 130, 20, {184, 52, 48, 255}, {255, 136, 128, 255},
                       BtnIcon::Triangle, tr("ui.skip_pack", "SKIP PACK"), kColWhite, FontSize::Tiny);

        drawIconButton(390, 248, 82, 20, {28, 34, 42, 220}, kColBorder,
                       BtnIcon::Circle, tr("ui.info", "INFO"), kColGold, FontSize::Tiny);
        return;
    }

    if (game.phase() == GamePhase::Shop) {
        const bool canReroll = (game.money() - game.rerollCost() >= game.minAllowedMoney());
        const bool inShopZone = (focusZone == FocusZone::Shop || focusZone == FocusZone::ShopExtras);
        const bool canBuyUse = (focusZone == FocusZone::Shop && game.canBuyAndUseShopOffer(cursorIdx));
        if (canBuyUse) {
            drawIconButton(128, 248, 66, 20, {30, 108, 210, 255}, {126, 194, 255, 255},
                           BtnIcon::Square, tr("ui.next", "NEXT"), kColWhite, FontSize::Tiny);
            drawIconButton(197, 248, 80, 20,
                           canReroll ? SDL_Color{46, 134, 72, 255} : SDL_Color{38, 44, 52, 210},
                           canReroll ? kColGreen : kColBorder,
                           BtnIcon::Triangle, std::string(tr("ui.roll", "ROLL")) + " $" + std::to_string(game.rerollCost()),
                           canReroll ? kColWhite : kColMuted, FontSize::Tiny);
            drawIconButton(280, 248, 54, 20, {184, 128, 34, 255}, kColGold,
                           BtnIcon::Cross, tr("ui.buy", "BUY"), kColWhite, FontSize::Tiny);
            drawIconButton(337, 248, 82, 20, {214, 62, 50, 255}, {255, 168, 120, 255},
                           BtnIcon::R1, tr("ui.buy_and_use", "BUY&USE"), kColWhite, FontSize::Tiny);
            drawIconButton(422, 248, 50, 20, {28, 34, 42, 220}, kColBorder,
                           BtnIcon::Circle, tr("ui.info", "INFO"), kColGold, FontSize::Tiny);
        } else {
            drawIconButton(128, 248, 88, 20, {30, 108, 210, 255}, {126, 194, 255, 255},
                           BtnIcon::Square, tr("ui.next", "NEXT"), kColWhite, FontSize::Tiny);
            drawIconButton(220, 248, 96, 20,
                           canReroll ? SDL_Color{46, 134, 72, 255} : SDL_Color{38, 44, 52, 210},
                           canReroll ? kColGreen : kColBorder,
                           BtnIcon::Triangle,
                           inShopZone ? (std::string(tr("ui.reroll", "REROLL")) + " $" + std::to_string(game.rerollCost())) : std::string(tr("ui.sell", "SELL")),
                           canReroll || !inShopZone ? kColWhite : kColMuted, FontSize::Tiny);
            drawIconButton(320, 248, 74, 20, {184, 128, 34, 255}, kColGold,
                           BtnIcon::Cross, inShopZone ? tr("ui.buy", "BUY") : tr("ui.use", "USE"), kColWhite, FontSize::Tiny);
            drawIconButton(398, 248, 74, 20, {28, 34, 42, 220}, kColBorder,
                           BtnIcon::Circle, tr("ui.info", "INFO"), kColGold, FontSize::Tiny);
        }
        return;
    }

    const bool playOk = game.canPlay() && !busy;
    const bool discOk = game.canDiscard() && !busy;

    drawIconButton(128, 248, 80, 20,
                   playOk ? SDL_Color{30, 108, 210, 255} : SDL_Color{38, 44, 52, 210},
                   playOk ? SDL_Color{126, 194, 255, 255} : kColBorder,
                   BtnIcon::Square, tr("ui.play_hand", "PLAY"), playOk ? kColWhite : kColMuted, FontSize::Small);

    drawIconButton(212, 248, 80, 20,
                   discOk ? SDL_Color{202, 52, 46, 255} : SDL_Color{38, 44, 52, 210},
                   discOk ? SDL_Color{255, 138, 130, 255} : kColBorder,
                   BtnIcon::Triangle, tr("ui.disc_hand", "DISC"), discOk ? kColWhite : kColMuted, FontSize::Small);

    const bool byRank = (game.sortMode() == SortMode::ByRank);
    drawIconButton(296, 248, 54, 20,
                   byRank ? SDL_Color{184, 128, 34, 255} : SDL_Color{34, 42, 50, 220},
                   byRank ? kColGold : kColBorder,
                   BtnIcon::L1, tr("ui.rank", "RANK"), kColWhite, FontSize::Tiny);

    drawIconButton(354, 248, 54, 20,
                   !byRank ? SDL_Color{184, 128, 34, 255} : SDL_Color{34, 42, 50, 220},
                   !byRank ? kColGold : kColBorder,
                   BtnIcon::R1, tr("ui.suit", "SUIT"), kColWhite, FontSize::Tiny);

    drawIconButton(412, 248, 60, 20, {28, 34, 42, 220}, kColBorder,
                   BtnIcon::Circle, tr("ui.info", "INFO"), kColGold, FontSize::Tiny);
}

void GameRenderer::drawCashOut(const GameState& game, const UIAnimator& anim, const LobbyUIState& lobby) {
    // Build (and compress) the Cash Out breakdown rows
    std::vector<PayoutLine> lines = game.lastPayoutLines();
    if (lines.empty() && game.lastRoundPayout() != 0) {
        lines.push_back(PayoutLine{"Cash Out", game.lastRoundPayout()});
    }
    if (static_cast<int>(lines.size()) > kCashOutMaxRows) {
        int rest = 0;
        const size_t keep = static_cast<size_t>(kCashOutMaxRows - 1);
        for (size_t i = keep; i < lines.size(); ++i) rest += lines[i].amount;
        const size_t extra = lines.size() - keep;
        lines.resize(keep);
        lines.push_back(PayoutLine{"Other (" + std::to_string(extra) + " sources)", rest});
    }
    const int n = static_cast<int>(lines.size());
    const float now = anim.time();
    const int revealed = cashOutRevealedCount(lobby, now, n);
    const bool finished = cashOutFinished(lobby, now, n);
    const float el = (lobby.cashOutStart < 0.0f) ? 0.0f : (now - lobby.cashOutStart - 0.25f);

    // Dim background + dynamically sized panel based on row count
    SDL_Rect dim{0, 0, kScreenWidth, kScreenHeight};
    SDL_SetRenderDrawColor(r_, 6, 10, 16, 138);
    SDL_RenderFillRect(r_, &dim);

    const int rowsCount = std::max(1, n);
    constexpr int kRowH = 17;
    constexpr int kRowStep = 21; // 17px row + 4px vertical gap
    const int pw = 316;
    const int ph = 118 + rowsCount * kRowStep;
    const int px = 142; // Centered over playfield (right of sidebar)
    const int py = std::clamp((kScreenHeight - ph) / 2, 10, 68);

    drawPanel(px, py, pw, ph, {24, 34, 44, 252}, kColGold);
    assets_.drawText(tr("ui.blind_defeated", "BLIND DEFEATED!"), px + pw / 2, py + 8, kColGold, FontSize::Large, true);
    assets_.drawText(std::string(locBlindName(game.blindInfo())) + "  -  " + std::to_string(game.roundScore()) +
                     " / " + std::to_string(game.blindInfo().targetScore),
                     px + pw / 2, py + 31, kColMuted, FontSize::Tiny, true);
    SDL_SetRenderDrawColor(r_, 88, 102, 116, 255);
    SDL_RenderDrawLine(r_, px + 14, py + 45, px + pw - 14, py + 45);

    const int rowsTop = py + 52;
    int runningTotal = 0;
    for (int i = 0; i < n; ++i) {
        if (i >= revealed) break;
        float f = 1.0f;
        if (!lobby.cashOutRevealAll && i == revealed - 1 && !finished) {
            f = std::clamp((el - static_cast<float>(i) * kCashOutLineDelay) / (kCashOutLineDelay * 0.8f), 0.0f, 1.0f);
        }
        const int amount = static_cast<int>(std::lround(static_cast<float>(lines[i].amount) * f));
        runningTotal += amount;
        const int ry = rowsTop + i * kRowStep;
        const int slide = static_cast<int>((1.0f - f) * 20.0f);
        drawPanel(px + 14 + slide, ry, pw - 28, kRowH,
                  (i % 2 == 0) ? SDL_Color{32, 44, 56, 238} : SDL_Color{28, 38, 48, 238},
                  {58, 72, 88, 255});
        assets_.drawText(lines[i].label, px + 22 + slide, ry + 3, kColWhite, FontSize::Tiny, false);
        const std::string amt = (lines[i].amount >= 0 ? "+$" : "-$") + std::to_string(std::abs(amount));
        assets_.drawText(amt, px + pw - 38 + slide, ry + 3,
                         lines[i].amount >= 0 ? kColGold : kColRed, FontSize::Tiny, true);
    }

    // Total row (8px below the last row slot, zero overlap!)
    const int total = finished ? game.lastRoundPayout() : runningTotal;
    const int ty = rowsTop + rowsCount * kRowStep + 4;
    drawPanel(px + 14, ty, pw - 28, 22, {44, 36, 18, 248}, kColGold);
    assets_.drawText(tr("ui.total", "TOTAL"), px + 22, ty + 5, kColGold, FontSize::Small, false);
    const float pulse = finished ? 1.0f : (0.85f + 0.15f * std::sin(now * 14.0f));
    const Uint8 pa = static_cast<Uint8>(255.0f * pulse);
    assets_.drawText("+$" + std::to_string(total), px + pw - 46, ty + 4, {255, 214, 72, pa}, FontSize::Medium, true);

    // Footer button (8px below TOTAL box, 10px above panel bottom!)
    const int by = ty + 22 + 8;
    if (finished) {
        drawIconButton(px + 54, by, pw - 108, 22, {30, 114, 212, 255}, {126, 194, 255, 255},
                       BtnIcon::Cross, std::string(tr("ui.cash_out", "CASH OUT")) + "  +$" + std::to_string(game.lastRoundPayout()), kColWhite, FontSize::Small);
    } else {
        drawIconButton(px + 96, by, pw - 192, 22, {52, 60, 72, 255}, kColBorder,
                       BtnIcon::Cross, tr("ui.skip_pack", "SKIP"), kColWhite, FontSize::Small);
    }
}

void GameRenderer::drawModals(const GameState& game, const UIAnimator& anim, const LobbyUIState& lobby) {
    if (anim.isScoring()) return;

    if (game.phase() == GamePhase::RoundWon) {
        drawCashOut(game, anim, lobby);
    } else if (game.phase() == GamePhase::Victory) {
        drawPanel(134, 68, 332, 132, {24, 34, 44, 250}, kColGold);
        if (SDL_Texture* tr = assets_.trophy()) {
            SDL_Rect tL{226, 75, 20, 20};
            SDL_Rect tR{354, 75, 20, 20};
            SDL_RenderCopy(r_, tr, nullptr, &tL);
            SDL_RenderCopy(r_, tr, nullptr, &tR);
        }
        assets_.drawText(tr("ui.you_win", "YOU WIN!"), 300, 76, kColGold, FontSize::Large, true);
        const std::string modeInfo = (game.challenge() != ChallengeId::None)
            ? std::string(locChalName(game.challenge()))
            : (std::string(locDeckName(game.deckType())) + " - " + locStakeName(game.stake()));
        assets_.drawText(std::string(tr("ui.ante_8_cleared", "Ante 8 Cleared!")) + "  (" + modeInfo + ")", 300, 102, kColGreen, FontSize::Tiny, true);
        assets_.drawText(std::string(tr("ui.cash_out", "Cash Out")) + ": +$" + std::to_string(game.lastRoundPayout()) +
                         "   |   Seed: " + game.seedText(),
                         300, 120, kColGold, FontSize::Small, true);
        assets_.drawText(std::string(tr("ui.endless", "ENDLESS")) + " / " + tr("ui.new_run", "NEW RUN"),
                         300, 140, kColWhite, FontSize::Tiny, true);

        drawIconButton(146, 164, 102, 22, {30, 114, 212, 255}, {126, 194, 255, 255},
                       BtnIcon::Cross, tr("ui.endless", "ENDLESS"), kColWhite, FontSize::Tiny);
        drawIconButton(252, 164, 96, 22, {42, 132, 74, 255}, kColGreen,
                       BtnIcon::Square, tr("ui.new_run", "NEW RUN"), kColWhite, FontSize::Tiny);
        drawIconButton(352, 164, 102, 22, {52, 60, 72, 255}, kColBorder,
                       BtnIcon::Circle, tr("ui.main_menu", "MAIN MENU"), kColWhite, FontSize::Tiny);
    } else if (game.phase() == GamePhase::GameOver) {
        drawPanel(144, 78, 312, 104, {44, 20, 24, 248}, kColRed);
        assets_.drawText(tr("ui.game_over", "GAME OVER"), 300, 86, kColRed, FontSize::Large, true);
        assets_.drawText(std::string(tr("ui.reached_ante", "Reached Ante")) + " " + std::to_string(game.ante()) + " - " + locBlindName(game.blindInfo()),
                         300, 114, kColWhite, FontSize::Small, true);
        assets_.drawText("Seed: " + game.seedText(), 300, 132, kColGold, FontSize::Tiny, true);
        drawIconButton(164, 152, 130, 20, {196, 52, 46, 255}, {255, 140, 132, 255},
                       BtnIcon::Cross, tr("ui.new_run", "New Run"), kColWhite, FontSize::Tiny);
        drawIconButton(306, 152, 130, 20, {46, 56, 68, 255}, kColBorder,
                       BtnIcon::Circle, tr("ui.main_menu", "Main Menu"), kColWhite, FontSize::Tiny);
    }
}

void GameRenderer::drawEffectsOverlay(const UIAnimator& anim) {
    // Sparkle particles
    for (const auto& pt : anim.particles()) {
        const float ratio = 1.0f - std::clamp(pt.life / pt.maxLife, 0.0f, 1.0f);
        const Uint8 a = static_cast<Uint8>(ratio * 245.0f);
        SDL_Rect r{static_cast<int>(pt.x) - pt.size / 2, static_cast<int>(pt.y) - pt.size / 2, pt.size, pt.size};
        SDL_SetRenderDrawColor(r_, pt.r, pt.g, pt.b, a);
        SDL_RenderFillRect(r_, &r);
    }

    // Floating money / general popups (when not already drawn by scoring area)
    if (!anim.isScoring()) {
        for (const auto& p : anim.popups()) {
            SDL_Color bg = p.isGold ? SDL_Color{154, 112, 20, 238}
                                    : (p.isMult ? SDL_Color{206, 52, 46, 235} : SDL_Color{28, 106, 212, 235});
            SDL_Color bd = p.isGold ? kColGold
                                    : (p.isMult ? SDL_Color{255, 150, 140, 255} : SDL_Color{140, 206, 255, 255});
            const int pw = std::max(34, static_cast<int>(p.text.size()) * 8 + 10);
            const int ph = 15;
            drawPanel(static_cast<int>(p.x) - pw / 2, static_cast<int>(p.y) - ph / 2, pw, ph, bg, bd);
            assets_.drawText(p.text, static_cast<int>(p.x), static_cast<int>(p.y) - 6, kColWhite, FontSize::Small, true);
        }
    }

    // Consumable Use Animation (Tarot / Planet / Spectral flying to center + glow + banner)
    if (anim.isConsumableAnimating()) {
        const float t = anim.consAnimTimer();
        const ConsumableDef& def = getConsumableDef(anim.consAnimId());

        float scale = 1.0f;
        float cx = 300.0f;
        float cy = 122.0f;
        Uint8 alpha = 255;

        if (t < 0.22f) {
            const float u = t / 0.22f;
            const float ease = 1.0f - (1.0f - u) * (1.0f - u);
            cx = 400.0f + (300.0f - 400.0f) * ease;
            cy = 34.0f + (122.0f - 34.0f) * ease;
            scale = 1.0f + 0.45f * ease;
        } else if (t < 0.58f) {
            const float pulse = std::sin((t - 0.22f) * 20.0f) * 0.08f;
            scale = 1.45f + pulse;
            cy = 122.0f + std::sin(t * 14.0f) * 2.5f;
        } else {
            const float u = std::clamp((t - 0.58f) / 0.24f, 0.0f, 1.0f);
            scale = 1.45f * (1.0f - 0.35f * u);
            alpha = static_cast<Uint8>(255.0f * (1.0f - u));
        }

        const int w = static_cast<int>(kCardW * scale);
        const int h = static_cast<int>(kCardH * scale);
        const int dx = static_cast<int>(cx) - w / 2;
        const int dy = static_cast<int>(cy) - h / 2;

        SDL_Color haloCol{210, 118, 255, static_cast<Uint8>(alpha * 0.55f)};
        if (def.kind == ConsumableKind::Planet) haloCol = {86, 186, 255, static_cast<Uint8>(alpha * 0.55f)};
        else if (def.kind == ConsumableKind::Spectral) haloCol = {112, 146, 255, static_cast<Uint8>(alpha * 0.65f)};

        SDL_Rect halo{dx - 6, dy - 6, w + 12, h + 12};
        SDL_SetRenderDrawColor(r_, haloCol.r, haloCol.g, haloCol.b, haloCol.a);
        SDL_RenderFillRect(r_, &halo);

        if (SDL_Texture* tex = assets_.tarots()) {
            SDL_SetTextureAlphaMod(tex, alpha);
            SDL_Rect src{def.spriteCol * kCardW, def.spriteRow * kCardH, kCardW, kCardH};
            SDL_Rect dst{dx, dy, w, h};
            SDL_RenderCopy(r_, tex, &src, &dst);
            SDL_SetTextureAlphaMod(tex, 255);
        }

        if (!anim.consAnimBanner().empty() && t > 0.14f) {
            drawPanel(142, 166, 316, 22, {18, 22, 32, static_cast<Uint8>(alpha * 0.92f)}, kColGold);
            assets_.drawText(anim.consAnimBanner(), 300, 171, kColGold, FontSize::Tiny, true);
        }
    }

    // Subtle flash on burst / consumable trigger
    if (anim.flashAlpha() > 0.02f) {
        SDL_Rect fl{126, 6, kScreenWidth - 130, kScreenHeight - 12};
        SDL_SetRenderDrawColor(r_, 255, 244, 210, static_cast<Uint8>(anim.flashAlpha() * 95.0f));
        SDL_RenderFillRect(r_, &fl);
    }
}

void GameRenderer::drawRunInfoModal(const GameState& game, const LobbyUIState& lobby) {
    SDL_Rect bg{0, 0, kScreenWidth, kScreenHeight};
    SDL_SetRenderDrawColor(r_, 8, 12, 18, 196);
    SDL_RenderFillRect(r_, &bg);

    const int px = 14;
    const int py = 10;
    const int pw = 452;
    const int ph = 252;
    drawPanel(px, py, pw, ph, {22, 28, 36, 250}, kColGold);

    const int tab = std::clamp(lobby.runInfo.tab, 0, 2);
    const char* tabLabels[3] = {
        tr("ui.poker_hands", "POKER HANDS"),
        tr("ui.deck_viewer", "DECK VIEWER"),
        tr("ui.blinds_and_run", "BLINDS & RUN"),
    };
    const SDL_Color tabCols[3] = {
        {32, 110, 208, 255},
        {42, 132, 82, 255},
        {146, 46, 78, 255},
    };
    for (int i = 0; i < 3; ++i) {
        const int tx = px + 10 + i * 116;
        const bool active = (tab == i);
        drawPanel(tx, py + 8, 112, 20, active ? tabCols[i] : kColSubPanel, active ? kColGold : kColBorder);
        assets_.drawText(tabLabels[i], tx + 56, py + 12, active ? kColWhite : kColMuted, FontSize::Tiny, true);
    }
    drawIconButton(px + pw - 90, py + 8, 80, 20, {168, 46, 44, 255}, {255, 136, 128, 255},
                   BtnIcon::Circle, tr("ui.close", "CLOSE"), kColWhite, FontSize::Tiny);

    if (tab == 0) {
        // Tab 0: All 12 Poker Hands (High Card .. Flush Five, excluding Royal Flush alias)
        static constexpr HandType kOrder[12] = {
            HandType::FlushFive,
            HandType::FlushHouse,
            HandType::FiveOfAKind,
            HandType::StraightFlush,
            HandType::FourOfAKind,
            HandType::FullHouse,
            HandType::Flush,
            HandType::Straight,
            HandType::ThreeOfAKind,
            HandType::TwoPair,
            HandType::Pair,
            HandType::HighCard,
        };
        const auto& levels = game.handLevels();
        for (int i = 0; i < 12; ++i) {
            const HandType ht = kOrder[i];
            const HandLevel& hl = levels[static_cast<size_t>(ht)];
            const bool isSecret = (ht == HandType::FiveOfAKind || ht == HandType::FlushHouse || ht == HandType::FlushFive);
            const bool hidden = isSecret && hl.timesPlayed == 0 && hl.level == 1;
            const int ry = py + 34 + i * 16;

            drawPanel(px + 10, ry, pw - 20, 15,
                      (i % 2 == 0) ? SDL_Color{26, 33, 42, 235} : SDL_Color{20, 25, 32, 235},
                      {46, 56, 68, 180});

            // Level badge
            const SDL_Color lvCol = (hl.level > 1) ? kColGold : kColMuted;
            assets_.drawText("Lv." + std::to_string(hl.level), px + 34, ry + 2, lvCol, FontSize::Tiny, true, false);

            // Hand name
            assets_.drawText(hidden ? "???" : locHandName(ht), px + 60, ry + 2,
                             hidden ? kColMuted : kColWhite, FontSize::Tiny, false, false);

            // Chips x Mult boxes
            drawPanel(px + 224, ry + 1, 56, 13, {24, 90, 186, 240}, {100, 178, 255, 220});
            assets_.drawText(hidden ? "?" : std::to_string(hl.chips()), px + 252, ry + 2, kColWhite, FontSize::Tiny, true, false);

            assets_.drawText("x", px + 288, ry + 2, kColRed, FontSize::Tiny, true, false);

            drawPanel(px + 296, ry + 1, 56, 13, {186, 44, 42, 240}, {255, 130, 124, 220});
            assets_.drawText(hidden ? "?" : std::to_string(hl.mult()), px + 324, ry + 2, kColWhite, FontSize::Tiny, true, false);

            // Times played
            assets_.drawText("#" + std::to_string(hl.timesPlayed), px + 406, ry + 2,
                             hl.timesPlayed > 0 ? kColGold : kColMuted, FontSize::Tiny, true, false);
        }
    } else if (tab == 1) {
        // Tab 1: Deck Viewer (Remaining Draw Pile vs Full Deck)
        const bool full = lobby.runInfo.showFullDeck;
        const std::vector<Card>& cards = full ? game.fullDeck() : game.drawPile();

        int suitCounts[4] = {0, 0, 0, 0};
        int cellCount[4][13] = {};
        bool cellSpecial[4][13] = {};
        int stoneCount = 0;
        int enhCount = 0;
        int edCount = 0;
        int sealCount = 0;
        int faceCount = 0;
        int aceCount = 0;

        for (const Card& c : cards) {
            if (c.enhancement != Enhancement::None) ++enhCount;
            if (c.edition != Edition::Base) ++edCount;
            if (c.seal != Seal::None) ++sealCount;
            if (c.enhancement == Enhancement::Stone) {
                ++stoneCount;
                continue;
            }
            const int s = static_cast<int>(c.suit);
            const int r = static_cast<int>(c.rank);
            if (s >= 0 && s < 4 && r >= 0 && r < 13) {
                ++suitCounts[s];
                ++cellCount[s][r];
                if (c.enhancement != Enhancement::None || c.edition != Edition::Base || c.seal != Seal::None) {
                    cellSpecial[s][r] = true;
                }
            }
            if (c.isFaceCard()) ++faceCount;
            if (c.rank == Rank::Ace) ++aceCount;
        }

        // Top mode toggle & suit counts
        const std::string modeTxt = full
            ? (std::string(tr("ui.full_deck", "FULL DECK")) + " (" + std::to_string(cards.size()) + ")")
            : (std::string(tr("ui.draw_pile", "DRAW PILE")) + " (" + std::to_string(cards.size()) + "/" + std::to_string(game.fullDeck().size()) + ")");
        drawIconButton(px + 10, py + 34, 174, 20,
                       full ? SDL_Color{42, 118, 72, 240} : SDL_Color{32, 96, 174, 240}, kColGold,
                       BtnIcon::Cross, modeTxt, kColWhite, FontSize::Tiny);

        const char* sTag[4] = {"H:", "C:", "D:", "S:"};
        static constexpr int kSuitUiCol[4] = {0, 2, 1, 3}; // ui_assets.png row 1: 0=Hearts, 1=Diams, 2=Clubs, 3=Spades
        const SDL_Color sCol[4] = {
            {255, 96, 96, 255},
            {96, 198, 168, 255},
            {255, 176, 66, 255},
            {210, 222, 240, 255},
        };
        SDL_Texture* uiTex = assets_.uiAssets(highContrast_);
        for (int s = 0; s < 4; ++s) {
            const int bx = px + 192 + s * 62;
            drawPanel(bx, py + 34, 58, 20, kColSubPanel, sCol[s]);
            if (uiTex) {
                SDL_Rect sSrc{kSuitUiCol[s] * 18, 18, 18, 18};
                SDL_Rect sDst{bx + 6, py + 37, 14, 14};
                SDL_RenderCopy(r_, uiTex, &sSrc, &sDst);
                assets_.drawText(std::to_string(suitCounts[s]), bx + 38, py + 38, sCol[s], FontSize::Small, true);
            } else {
                assets_.drawText(std::string(sTag[s]) + " " + std::to_string(suitCounts[s]),
                                 bx + 29, py + 38, sCol[s], FontSize::Tiny, true);
            }
        }

        // 4x13 Rank x Suit Matrix (Ace down to 2)
        static constexpr const char* kRankCols[13] = {"A", "K", "Q", "J", "10", "9", "8", "7", "6", "5", "4", "3", "2"};
        const char* kSuitNames[4] = {
            tr("ui.suit_hearts", "Hearts"),
            tr("ui.suit_clubs", "Clubs"),
            tr("ui.suit_diams", "Diams"),
            tr("ui.suit_spades", "Spades"),
        };
        const int gx = px + 62;
        const int gy = py + 62;
        const int cw = 29;
        const int ch = 30;

        for (int col = 0; col < 13; ++col) {
            assets_.drawText(kRankCols[col], gx + col * cw + cw / 2, gy, kColGold, FontSize::Tiny, true, false);
        }
        for (int s = 0; s < 4; ++s) {
            const int ry = gy + 14 + s * ch;
            if (uiTex) {
                SDL_Rect sSrc{kSuitUiCol[s] * 18, 18, 18, 18};
                SDL_Rect sDst{px + 10, ry + 6, 15, 15};
                SDL_RenderCopy(r_, uiTex, &sSrc, &sDst);
                assets_.drawText(kSuitNames[s], px + 44, ry + 8, sCol[s], FontSize::Micro, true, false);
            } else {
                assets_.drawText(kSuitNames[s], px + 34, ry + 8, sCol[s], FontSize::Tiny, true, false);
            }
            for (int col = 0; col < 13; ++col) {
                const int rankIdx = 12 - col; // Ace (12) -> Two (0)
                const int cnt = cellCount[s][rankIdx];
                const bool spec = cellSpecial[s][rankIdx];
                const int cx = gx + col * cw;
                SDL_Color fill = (cnt > 0) ? SDL_Color{30, 38, 48, 235} : SDL_Color{16, 20, 26, 180};
                SDL_Color border = spec ? kColGold : ((cnt > 0) ? kColBorder : SDL_Color{34, 40, 48, 160});
                drawPanel(cx + 1, ry + 1, cw - 2, ch - 4, fill, border);
                assets_.drawText(std::to_string(cnt), cx + cw / 2, ry + 8,
                                 cnt > 0 ? (spec ? kColGold : kColWhite) : SDL_Color{76, 86, 98, 255},
                                 FontSize::Small, true, false);
            }
        }

        // Bottom modifiers summary
        drawPanel(px + 10, py + 202, pw - 20, 24, kColSubPanel, kColBorder);
        const std::string modSummary =
            "Aces: " + std::to_string(aceCount) +
            "  |  Faces: " + std::to_string(faceCount) +
            "  |  Enhanced: " + std::to_string(enhCount) +
            "  |  Editions: " + std::to_string(edCount) +
            "  |  Seals: " + std::to_string(sealCount) +
            (stoneCount > 0 ? ("  |  Stone: " + std::to_string(stoneCount)) : "");
        assets_.drawText(modSummary, kScreenWidth / 2, py + 209, kColWhite, FontSize::Tiny, true, false);
    } else {
        // Tab 2: Blinds & Run Summary
        const BlindType types[3] = {BlindType::Small, BlindType::Big, BlindType::Boss};
        const int curIdx = static_cast<int>(game.blindType());
        const int stLvl = static_cast<int>(game.stake());
        for (int i = 0; i < 3; ++i) {
            BlindInfo bi = (types[i] == BlindType::Boss)
                               ? createBlindInfo(game.ante(), BlindType::Boss, game.currentAnteBoss(), stLvl)
                               : createBlindInfo(game.ante(), types[i], stLvl);
            if (game.deckType() == DeckType::Plasma) bi.targetScore *= 2;
            const int bx = px + 14 + i * 144;
            const int by = py + 38;
            const int bw = 136;
            const int bh = 128;
            const bool isCur = (i == curIdx);
            const bool isPast = (i < curIdx);
            const bool wasSkipped = isPast && ((game.skippedBlindsMask() & (1u << i)) != 0);

            drawPanel(bx, by, bw, bh, isPast ? SDL_Color{18, 22, 28, 210} : kColSubPanel,
                      isCur ? kColGold : kColBorder);
            assets_.drawText(locBlindName(bi), bx + bw / 2, by + 8, isCur ? kColGold : kColWhite, FontSize::Small, true);
            if (SDL_Texture* bChips = assets_.blindChips()) {
                const int idx = bi.chipIconIndex;
                SDL_Rect src{(idx % 8) * 24, (idx / 8) * 24, 24, 24};
                SDL_Rect dst{bx + (bw - 26) / 2, by + 26, 26, 26};
                SDL_RenderCopy(r_, bChips, &src, &dst);
            }
            assets_.drawText(formatCompactNum(bi.targetScore), bx + bw / 2, by + 56, kColRed, FontSize::Small, true);
            assets_.drawText(std::string(tr("ui.reward", "Reward")) + ": $" + std::to_string(bi.rewardMoney), bx + bw / 2, by + 72, kColGold, FontSize::Tiny, true);
            if (i == 2 && bi.description && bi.description[0] != '\0') {
                assets_.drawTextWrapped(locBlindDesc(bi), bx + bw / 2, by + 84, bw - 10,
                                        {255, 168, 178, 255}, FontSize::Micro, true, true, 2);
            }
            const char* status = isPast ? (wasSkipped ? tr("ui.skipped", "SKIPPED") : tr("ui.defeated", "DEFEATED"))
                                        : (isCur ? tr("ui.current", "CURRENT") : tr("ui.upcoming", "UPCOMING"));
            const SDL_Color stCol = isPast ? (wasSkipped ? kColGold : kColGreen) : (isCur ? kColGold : kColMuted);
            assets_.drawText(status, bx + bw / 2, by + 112, stCol, FontSize::Tiny, true);
        }

        // Run summary panel
        drawPanel(px + 14, py + 174, pw - 28, 52, kColSubPanel, kColBorder);
        assets_.drawText(std::string(locDeckName(game.deckType())) + " - " + locDeckDesc(game.deckType()),
                         kScreenWidth / 2, py + 182, kColGold, FontSize::Tiny, true);
        const std::string stats =
            std::string(tr("ui.ante", "Ante")) + " " + std::to_string(game.ante()) + "/8  |  " +
            tr("ui.round", "Round") + " " + std::to_string(game.roundNumber()) +
            "  |  " + tr("ui.jokers", "Jokers") + " " + std::to_string(game.jokers().size()) + "/" + std::to_string(game.maxJokerSlots()) +
            "  |  " + tr("ui.voucher", "Vouchers") + ": " + std::to_string(game.ownedVoucherCount());
        assets_.drawText(stats, kScreenWidth / 2, py + 202, kColWhite, FontSize::Tiny, true);
    }

    drawButtonIcon(BtnIcon::L1, 74, py + ph - 18, 13);
    drawButtonIcon(BtnIcon::R1, 88, py + ph - 18, 13);
    assets_.drawText(tr("ui.switch_tab", "Switch Tab"), 104, py + ph - 16, kColMuted, FontSize::Tiny, false);
    drawButtonIcon(BtnIcon::Cross, 184, py + ph - 18, 13);
    assets_.drawText(tr("ui.draw_full_deck", "Draw/Full Deck"), 200, py + ph - 16, kColMuted, FontSize::Tiny, false);
    drawButtonIcon(BtnIcon::Circle, 304, py + ph - 18, 13);
    assets_.drawText(tr("ui.close", "Close"), 320, py + ph - 16, kColMuted, FontSize::Tiny, false);
}

void GameRenderer::drawPauseMenu(const GameState& game, const LobbyUIState& lobby) {
    // Full-screen dim backdrop
    SDL_Rect bg{0, 0, kScreenWidth, kScreenHeight};
    SDL_SetRenderDrawColor(r_, 8, 12, 18, 188);
    SDL_RenderFillRect(r_, &bg);

    const int px = 104;
    const int py = 12;
    const int pw = 272;
    const int ph = 248;
    drawPanel(px, py, pw, ph, {22, 28, 36, 250}, kColGold);

    assets_.drawText(tr("ui.paused", "PAUSED"), kScreenWidth / 2, py + 6, kColGold, FontSize::Large, true);
    const std::string sub = std::string(locDeckName(game.deckType())) +
                            " | " + tr("ui.ante", "Ante") + " " + std::to_string(game.ante()) +
                            " | Seed: " + game.seedText();
    assets_.drawText(sub, kScreenWidth / 2, py + 28, kColMuted, FontSize::Tiny, true);
    if (lobby.unsaved) {
        assets_.drawText(tr("ui.unsaved_warn", "* UNSAVED PROGRESS - no autosave, use SAVE GAME"), kScreenWidth / 2, py + 37,
                         kColGold, FontSize::Micro, true);
    }

    static constexpr const char* kSpeedLabels[3] = {"1x", "2x", "4x"};
    const int spdIdx = std::clamp(lobby.pause.speedLevel, 0, 2);
    const std::string musVal = lobby.pause.muted ? tr("ui.muted", "MUTED") : (std::to_string(lobby.pause.musicVolume) + "%");
    const std::string sfxVal = lobby.pause.muted ? tr("ui.muted", "MUTED") : (std::to_string(lobby.pause.sfxVolume) + "%");

    const std::string hcVal = lobby.profile.highContrastCards ? tr("ui.on", "ON") : tr("ui.off", "OFF");

    struct Row {
        const char* label;
        std::string value;
        SDL_Color activeFill;
        bool hasArrows;
    };
    const Row rows[10] = {
        {tr("ui.resume", "RESUME"),               "",                   {34, 122, 74, 255},  false},
        {tr("ui.game_speed", "GAME SPEED"),       kSpeedLabels[spdIdx], {34, 96, 174, 255},  true},
        {tr("ui.music_volume", "MUSIC VOLUME"),   musVal,               {34, 96, 174, 255},  true},
        {tr("ui.sfx_volume", "SFX VOLUME"),       sfxVal,               {34, 96, 174, 255},  true},
        {tr("ui.high_contrast", "HIGH CONTRAST"), hcVal,                {38, 124, 152, 255}, true},
        {tr("ui.save_game", "SAVE GAME"),         "",                   {34, 138, 96, 255},  false},
        {tr("ui.load_game", "LOAD GAME"),         "",                   {34, 116, 160, 255}, false},
        {tr("ui.new_run", "NEW RUN"),             "",                   {184, 114, 30, 255}, false},
        {tr("ui.main_menu", "MAIN MENU"),         "",                   {154, 52, 86, 255},  false},
        {tr("ui.quit_game", "QUIT GAME"),         "",                   {186, 42, 42, 255},  false},
    };

    const int rx = px + 14;
    const int rw = pw - 28;
    const int rh = 16;
    for (int i = 0; i < 10; ++i) {
        const int ry = py + 41 + i * 18;
        const bool sel = (lobby.pause.cursor == i);
        const SDL_Color fill = sel ? rows[i].activeFill : kColSubPanel;
        const SDL_Color border = sel ? kColGold : kColBorder;
        drawPanel(rx, ry, rw, rh, fill, border);
        if (sel) {
            SDL_Rect hl{rx - 1, ry - 1, rw + 2, rh + 2};
            SDL_SetRenderDrawColor(r_, 255, 215, 64, 255);
            SDL_RenderDrawRect(r_, &hl);
        }

        if (rows[i].hasArrows) {
            assets_.drawText(rows[i].label, rx + 10, ry + 2, kColWhite, FontSize::Small, false);
            const std::string valTxt = "< " + rows[i].value + " >";
            assets_.drawText(valTxt, rx + rw - 44, ry + 2, sel ? kColGold : kColWhite, FontSize::Small, true);
        } else {
            assets_.drawText(rows[i].label, rx + rw / 2, ry + 2, kColWhite, FontSize::Small, true);
        }
    }

    drawButtonIcon(BtnIcon::Cross, 122, py + ph - 18, 13);
    assets_.drawText(tr("ui.select", "Select"), 138, py + ph - 16, kColMuted, FontSize::Tiny, false);
    drawButtonIcon(BtnIcon::Left, 186, py + ph - 18, 13);
    drawButtonIcon(BtnIcon::Right, 200, py + ph - 18, 13);
    assets_.drawText(tr("ui.adjust", "Adjust"), 216, py + ph - 16, kColMuted, FontSize::Tiny, false);
    drawButtonIcon(BtnIcon::Circle, 266, py + ph - 18, 13);
    assets_.drawText(std::string("/ START ") + tr("ui.resume", "Resume"), 282, py + ph - 16, kColMuted, FontSize::Tiny, false);
}

void GameRenderer::render(const GameState& game, const UIAnimator& anim,
                          FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby) {
    renderScene(game, anim, focusZone, cursorIdx, lobby);
    if (!lobby.toast.empty() && anim.time() < lobby.toastUntil) {
        const int tw = std::min(440, std::max(160, assets_.measureTextWidth(lobby.toast, FontSize::Small) + 24));
        drawPanel((kScreenWidth - tw) / 2, 112, tw, 28, {18, 24, 32, 246}, kColGold);
        assets_.drawText(lobby.toast, kScreenWidth / 2, 119, kColGold, FontSize::Small, true);
    }
}

void GameRenderer::renderScene(const GameState& game, const UIAnimator& anim,
                               FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby) {
    frameTime_ = anim.time();
    highContrast_ = lobby.profile.highContrastCards;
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
        drawBlindSelect(game, anim, focusZone, cursorIdx, lobby);
        drawEffectsOverlay(anim);
        if (lobby.runInfo.open) {
            drawRunInfoModal(game, lobby);
        }
        if (lobby.pause.open) {
            drawPauseMenu(game, lobby);
        }
        return;
    }

    drawBackground(anim.time());
    drawSidebar(game, anim);
    drawJokerAndConsumableTrays(game, anim, focusZone, cursorIdx, lobby.traySelected);

    if (game.phase() == GamePhase::Shop) {
        drawShopView(game, anim, focusZone, cursorIdx);
    } else if (game.phase() == GamePhase::BoosterPack) {
        drawBoosterPackView(game, anim, focusZone, cursorIdx, lobby.handMoveMode);
    } else {
        drawHandArea(game, anim, focusZone, cursorIdx, lobby.handMoveMode);
        drawDeckPile(game);
        drawScoringArea(anim);
        if (!anim.isScoring() && game.phase() == GamePhase::Playing &&
            (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables)) {
            drawTooltipBar(game, focusZone, cursorIdx);
        }
    }

    drawTraySelectionPopup(game, anim, focusZone, cursorIdx, lobby);
    drawActionBar(game, anim, focusZone, cursorIdx, lobby);
    drawModals(game, anim, lobby);
    drawEffectsOverlay(anim);
    if (lobby.runInfo.open) {
        drawRunInfoModal(game, lobby);
    }
    if (lobby.pause.open) {
        drawPauseMenu(game, lobby);
    }
}

} // namespace balatro::ui
