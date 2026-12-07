#pragma once

#include "../core/game_state.hpp"
#include "../core/save_manager.hpp"
#include "animator.hpp"
#include "assets.hpp"

#include <SDL2/SDL.h>

#include <array>

namespace balatro::ui {

enum class FocusZone : uint8_t {
    Hand = 0,
    Jokers,
    Consumables,
    Shop,
    ShopExtras
};

enum class BtnIcon : uint8_t {
    Cross = 0,
    Circle = 1,
    Square = 2,
    Triangle = 3,
    Up = 4,
    Down = 5,
    Left = 6,
    Right = 7,
    L1 = 8,
    R1 = 9
};

struct PauseUIState {
    bool open = false;
    int cursor = 0;         // 0=Resume, 1=Speed, 2=Music, 3=SFX, 4=New Run, 5=Main Menu
    int speedLevel = 0;     // 0=1x, 1=2x, 2=4x
    int musicVolume = 40;   // 0..100
    int sfxVolume = 70;     // 0..100
    bool muted = false;
};

struct RunInfoUIState {
    bool open = false;
    int tab = 0;            // 0=Poker Hands, 1=Deck, 2=Blinds
    bool showFullDeck = false; // false=Remaining Draw Pile, true=Full Deck
};

struct LobbyUIState {
    int menuCursor = 0;         // 0=CONTINUE/PLAY, ...
    int deckCursor = 0;         // 0..DeckType::Count-1
    int stakeCursor = 0;        // 0..StakeId::Count-1
    bool challengeMode = false;
    int challengeCursor = 1;    // 1..ChallengeId::Count-1
    bool editingSeed = false;
    int seedCharIdx = 0;        // 0..7
    std::string customSeed;     // empty = Random
    bool optionsOpen = false;
    bool githubOpen = false;
    int optionsCursor = 0;      // 0=Speed, 1=Music, 2=SFX, 3=UnlockAll, 4=ResetProfile, 5=Back
    bool confirmResetProfile = false;
    int collectionTab = 0;      // 0=Jokers, 1=Consumables
    int collectionCursor = 0;
    ProfileData profile{};
    RunSavePreview runSave{};
    PauseUIState pause{};
    RunInfoUIState runInfo{};
    // Animated Cash Out screen (RoundWon)
    float cashOutStart = -1.0f;     // animator time when the Cash Out reveal began (-1 = not started)
    bool cashOutRevealAll = false;  // player pressed X to skip the reveal
    // Manual native saves (PSP Saved Data Utility)
    int profileSlot = 0;            // 0..2 = last slot saved to / loaded from
    bool unsaved = false;           // progress changed since the last manual save/load
    std::string toast;              // transient status message (save/load results)
    float toastUntil = 0.0f;        // animator time when the toast disappears
    // Unlock All confirmation (disables RetroAchievements for this profile)
    bool confirmUnlockAll = false;
    // Tray selection state (grab Joker/Consumable to move, use, or sell via side mini-menu)
    bool traySelected = false;
    bool trayMoved = false;
    // Hand card reorder mode (DOWN grabs/drops focused card in hand for Death / card order)
    bool handMoveMode = false;
};

constexpr int kCashOutMaxRows = 6;
constexpr float kCashOutLineDelay = 0.38f;

inline int cashOutRowCount(const GameState& game) {
    int n = static_cast<int>(game.lastPayoutLines().size());
    if (n == 0 && game.lastRoundPayout() != 0) n = 1;
    return n > kCashOutMaxRows ? kCashOutMaxRows : n;
}

inline int cashOutRevealedCount(const LobbyUIState& lobby, float now, int total) {
    if (total <= 0) return 0;
    if (lobby.cashOutRevealAll) return total;
    if (lobby.cashOutStart < 0.0f) return 0;
    const float el = now - lobby.cashOutStart - 0.25f;
    if (el < 0.0f) return 0;
    const int r = static_cast<int>(el / kCashOutLineDelay) + 1;
    return r < total ? r : total;
}

inline bool cashOutFinished(const LobbyUIState& lobby, float now, int total) {
    if (total <= 0 || lobby.cashOutRevealAll) return true;
    if (lobby.cashOutStart < 0.0f) return false;
    return (now - lobby.cashOutStart - 0.25f) >= static_cast<float>(total) * kCashOutLineDelay;
}

class GameRenderer {
public:
    GameRenderer(SDL_Renderer* sdl, Assets& assets);

    void render(const GameState& game, const UIAnimator& anim,
                FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby);

private:
    void renderScene(const GameState& game, const UIAnimator& anim,
                     FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby);
    void drawLobbyBackground(float time);
    void drawMainMenu(const UIAnimator& anim, const LobbyUIState& lobby);
    void drawOptionsMenu(const UIAnimator& anim, const LobbyUIState& lobby);
    void drawDeckSelect(const UIAnimator& anim, const LobbyUIState& lobby);
    void drawCollection(const UIAnimator& anim, const LobbyUIState& lobby);
    void drawBlindSelect(const GameState& game, const UIAnimator& anim,
                         FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby);

    void drawBackground(float time);
    void drawSidebar(const GameState& game, const UIAnimator& anim);
    void drawJokerAndConsumableTrays(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx, bool traySelected);
    void drawTraySelectionPopup(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby);
    void drawScoringArea(const UIAnimator& anim);
    void drawHandArea(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx, bool handMoveMode = false);
    void drawDeckPile(const GameState& game);
    void drawShopView(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx);
    void drawBoosterPackView(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx, bool handMoveMode = false);
    void drawTooltipBar(const GameState& game, FocusZone focusZone, int cursorIdx);
    void drawActionBar(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby);
    void drawModals(const GameState& game, const UIAnimator& anim, const LobbyUIState& lobby);
    void drawCashOut(const GameState& game, const UIAnimator& anim, const LobbyUIState& lobby);
    void drawEffectsOverlay(const UIAnimator& anim);
    void drawRunInfoModal(const GameState& game, const LobbyUIState& lobby);
    void drawPauseMenu(const GameState& game, const LobbyUIState& lobby);

    void drawPanel(int x, int y, int w, int h, SDL_Color fill, SDL_Color border);
    void drawRarityBadge(uint8_t rarity, int x, int y, bool centered = false);
    void drawButtonIcon(BtnIcon icon, int x, int y, int size = 14);
    void drawIconButton(int x, int y, int w, int h, SDL_Color fill, SDL_Color border,
                        BtnIcon icon, const std::string& label, SDL_Color textCol,
                        FontSize size = FontSize::Tiny);
    void drawEditionOverlay(Edition edition, int x, int y);
    void drawEditionSideBox(Edition edition, int cardX, int cardY, bool preferLeft = false, bool placeBelow = false);
    void drawCard(const Card& card, int x, int y, bool focused, bool dimmed, bool glow,
                  DeckType deckBack = DeckType::Red, bool forcedLock = false);
    void drawJokerSprite(JokerId id, int x, int y, bool focused, bool glow,
                         Edition edition = Edition::Base, bool disabled = false,
                         bool faceDown = false, DeckType deckBack = DeckType::Red,
                         bool eternal = false, int perishableRounds = -1, bool rental = false);
    void drawConsumableSprite(ConsumableId id, int x, int y, bool focused, bool negative = false);
    void drawVoucherSprite(VoucherId id, int x, int y, bool focused);
    void drawBoosterSprite(BoosterPackType type, int x, int y, bool focused);

    SDL_Renderer* r_;
    Assets& assets_;
    float frameTime_ = 0.0f;
    bool highContrast_ = false;
};

} // namespace balatro::ui
