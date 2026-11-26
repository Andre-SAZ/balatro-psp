#pragma once

#include "../core/game_state.hpp"
#include "../core/save_manager.hpp"
#include "animator.hpp"
#include "assets.hpp"

#include <SDL2/SDL.h>

namespace balatro::ui {

enum class FocusZone : uint8_t {
    Hand = 0,
    Jokers,
    Consumables,
    Shop
};

struct LobbyUIState {
    int menuCursor = 0;         // 0=CONTINUE/PLAY, ...
    int deckCursor = 0;         // 0..3 (Red, Blue, Yellow, Green)
    int collectionTab = 0;      // 0=Jokers, 1=Consumables
    int collectionCursor = 0;
    ProfileData profile{};
    RunSavePreview runSave{};
};

class GameRenderer {
public:
    GameRenderer(SDL_Renderer* sdl, Assets& assets);

    void render(const GameState& game, const UIAnimator& anim,
                FocusZone focusZone, int cursorIdx, const LobbyUIState& lobby);

private:
    void drawLobbyBackground(float time);
    void drawMainMenu(const UIAnimator& anim, const LobbyUIState& lobby);
    void drawDeckSelect(const UIAnimator& anim, const LobbyUIState& lobby);
    void drawCollection(const UIAnimator& anim, const LobbyUIState& lobby);
    void drawBlindSelect(const GameState& game, const UIAnimator& anim);

    void drawBackground(float time);
    void drawSidebar(const GameState& game, const UIAnimator& anim);
    void drawJokerAndConsumableTrays(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx);
    void drawScoringArea(const UIAnimator& anim);
    void drawHandArea(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx);
    void drawDeckPile(const GameState& game);
    void drawShopView(const GameState& game, const UIAnimator& anim, FocusZone focusZone, int cursorIdx);
    void drawTooltipBar(const GameState& game, FocusZone focusZone, int cursorIdx);
    void drawActionBar(const GameState& game, const UIAnimator& anim, FocusZone focusZone);
    void drawModals(const GameState& game, const UIAnimator& anim);

    void drawPanel(int x, int y, int w, int h, SDL_Color fill, SDL_Color border);
    void drawCard(const Card& card, int x, int y, bool focused, bool dimmed, bool glow);
    void drawJokerSprite(JokerId id, int x, int y, bool focused, bool glow);
    void drawConsumableSprite(ConsumableId id, int x, int y, bool focused);

    SDL_Renderer* r_;
    Assets& assets_;
};

} // namespace balatro::ui
