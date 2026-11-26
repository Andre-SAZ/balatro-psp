#include "core/game_state.hpp"
#include "core/save_manager.hpp"
#include "ui/animator.hpp"
#include "ui/assets.hpp"
#include "ui/audio.hpp"
#include "ui/renderer.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <pspctrl.h>

#include <algorithm>
#include <ctime>

using namespace balatro;
using namespace balatro::ui;

namespace {
int zoneItemCount(const GameState& game, FocusZone zone) {
    switch (zone) {
        case FocusZone::Hand:        return static_cast<int>(game.hand().size());
        case FocusZone::Jokers:      return static_cast<int>(game.jokers().size());
        case FocusZone::Consumables: return static_cast<int>(game.consumables().size());
        case FocusZone::Shop:        return static_cast<int>(game.shopOffers().size());
    }
    return 0;
}
} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        return 1;
    }
    if ((IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG) == 0) {
        SDL_Quit();
        return 1;
    }
    if (TTF_Init() < 0) {
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    SDL_Window* window = SDL_CreateWindow(
        "Balatro PSP",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        kScreenWidth,
        kScreenHeight,
        0
    );
    if (!window) {
        TTF_Quit();
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* sdlRenderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!sdlRenderer) {
        sdlRenderer = SDL_CreateRenderer(window, -1, 0);
    }
    if (!sdlRenderer) {
        SDL_DestroyWindow(window);
        TTF_Quit();
        IMG_Quit();
        SDL_Quit();
        return 1;
    }

    SDL_SetRenderDrawBlendMode(sdlRenderer, SDL_BLENDMODE_BLEND);

    Assets assets;
    assets.load(sdlRenderer);

    AudioManager audio;
    audio.init();
    audio.startMusic();

    SaveManager saveMgr("save");

    GameRenderer gameRenderer(sdlRenderer, assets);
    UIAnimator animator;

    GameState game;
    game.setPhase(GamePhase::MainMenu);

    LobbyUIState lobby{};
    saveMgr.loadProfile(lobby.profile);
    lobby.runSave = saveMgr.peekRunSave();

    auto syncProfileAndSaveRun = [&](bool saveMidRun) {
        if (game.ante() > lobby.profile.bestAnte) {
            lobby.profile.bestAnte = game.ante();
        }
        for (const auto& j : game.jokers()) {
            lobby.profile.markJokerDiscovered(j.id);
        }
        for (const auto cid : game.consumables()) {
            lobby.profile.markConsumableDiscovered(cid);
        }
        saveMgr.saveProfile(lobby.profile);

        if (saveMidRun) {
            if (game.phase() == GamePhase::GameOver) {
                saveMgr.deleteRunSave();
            } else {
                saveMgr.saveRun(game);
            }
            lobby.runSave = saveMgr.peekRunSave();
        }
    };

    FocusZone focusZone = FocusZone::Hand;
    int cursorIdx = 0;
    SceCtrlData pad{};
    unsigned int prevButtons = 0;
    int analogCooldown = 0;
    bool running = true;
    bool playedWinSfx = false;
    bool recordedAnte8Win = false;

    Uint32 prevTicks = SDL_GetTicks();

    while (running) {
        const Uint32 nowTicks = SDL_GetTicks();
        float dt = static_cast<float>(nowTicks - prevTicks) / 1000.0f;
        prevTicks = nowTicks;
        if (dt < 0.001f) dt = 0.016f;
        if (dt > 0.05f) dt = 0.05f;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
        }

        sceCtrlPeekBufferPositive(&pad, 1);
        const unsigned int pressed = pad.Buttons & ~prevButtons;
        prevButtons = pad.Buttons;

        if (pressed & PSP_CTRL_SELECT) {
            audio.toggleMute();
        }

        if (analogCooldown > 0) --analogCooldown;
        const bool analogLeft = (pad.Lx < 64 && analogCooldown == 0);
        const bool analogRight = (pad.Lx > 192 && analogCooldown == 0);
        const bool moveLeft = (pressed & PSP_CTRL_LEFT) || analogLeft;
        const bool moveRight = (pressed & PSP_CTRL_RIGHT) || analogRight;
        if (analogLeft || analogRight) analogCooldown = 10;

        const GamePhase phase = game.phase();

        if (phase == GamePhase::MainMenu) {
            const int menuCount = lobby.runSave.valid ? 4 : 3;
            lobby.menuCursor = std::clamp(lobby.menuCursor, 0, menuCount - 1);

            if (pressed & PSP_CTRL_START) {
                running = false;
            }
            if (moveLeft) { lobby.menuCursor = (lobby.menuCursor + menuCount - 1) % menuCount; audio.play(Sfx::Button); }
            if (moveRight) { lobby.menuCursor = (lobby.menuCursor + 1) % menuCount; audio.play(Sfx::Button); }
            if (pressed & PSP_CTRL_CROSS) {
                audio.play(Sfx::Button);
                if (lobby.runSave.valid) {
                    if (lobby.menuCursor == 0) {
                        // CONTINUE saved mid-run
                        if (saveMgr.loadRun(game)) {
                            animator.reset();
                            animator.syncRoundScore(game.roundScore());
                            focusZone = (game.phase() == GamePhase::Shop) ? FocusZone::Shop : FocusZone::Hand;
                            cursorIdx = 0;
                            playedWinSfx = (game.phase() == GamePhase::RoundWon);
                        }
                    } else if (lobby.menuCursor == 1) {
                        game.setPhase(GamePhase::DeckSelect);
                    } else if (lobby.menuCursor == 2) {
                        lobby.collectionTab = 0;
                        lobby.collectionCursor = 0;
                        game.setPhase(GamePhase::Collection);
                    } else {
                        running = false;
                    }
                } else {
                    if (lobby.menuCursor == 0) {
                        game.setPhase(GamePhase::DeckSelect);
                    } else if (lobby.menuCursor == 1) {
                        lobby.collectionTab = 0;
                        lobby.collectionCursor = 0;
                        game.setPhase(GamePhase::Collection);
                    } else {
                        running = false;
                    }
                }
            }
        } else if (phase == GamePhase::DeckSelect) {
            const int deckCount = static_cast<int>(DeckType::Count);
            if (moveLeft) { lobby.deckCursor = (lobby.deckCursor + deckCount - 1) % deckCount; audio.play(Sfx::CardSelect); }
            if (moveRight) { lobby.deckCursor = (lobby.deckCursor + 1) % deckCount; audio.play(Sfx::CardSelect); }
            if (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_START)) {
                audio.play(Sfx::Cancel);
                game.setPhase(GamePhase::MainMenu);
            }
            if (pressed & PSP_CTRL_CROSS) {
                audio.play(Sfx::Button);
                const uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ SDL_GetTicks();
                game.startNewRun(seed, static_cast<DeckType>(lobby.deckCursor), true);
                ++lobby.profile.totalRuns;
                recordedAnte8Win = false;
                syncProfileAndSaveRun(true);
                animator.reset();
                animator.syncRoundScore(game.roundScore());
                focusZone = FocusZone::Hand;
                cursorIdx = 0;
            }
        } else if (phase == GamePhase::Collection) {
            const int total = (lobby.collectionTab == 0)
                ? totalJokerCount()
                : static_cast<int>(ConsumableId::Count);
            if (pressed & PSP_CTRL_LTRIGGER) {
                lobby.collectionTab = 0;
                lobby.collectionCursor = 0;
                audio.play(Sfx::Button);
            }
            if (pressed & PSP_CTRL_RTRIGGER) {
                lobby.collectionTab = 1;
                lobby.collectionCursor = 0;
                audio.play(Sfx::Button);
            }
            if (moveLeft && total > 0) { lobby.collectionCursor = (lobby.collectionCursor + total - 1) % total; audio.play(Sfx::CardSelect); }
            if (moveRight && total > 0) { lobby.collectionCursor = (lobby.collectionCursor + 1) % total; audio.play(Sfx::CardSelect); }
            if (pressed & PSP_CTRL_UP) {
                if (lobby.collectionCursor >= 10) { lobby.collectionCursor -= 10; audio.play(Sfx::CardSelect); }
            }
            if (pressed & PSP_CTRL_DOWN) {
                if (lobby.collectionCursor + 10 < total) { lobby.collectionCursor += 10; audio.play(Sfx::CardSelect); }
            }
            if (pressed & PSP_CTRL_SQUARE) {
                if (total > 20) {
                    lobby.collectionCursor = (lobby.collectionCursor + 20) % total;
                    audio.play(Sfx::Button);
                }
            }
            if (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_START)) {
                audio.play(Sfx::Cancel);
                game.setPhase(GamePhase::MainMenu);
            }
        } else if (phase == GamePhase::BlindSelect) {
            if (pressed & PSP_CTRL_START) {
                audio.play(Sfx::Cancel);
                syncProfileAndSaveRun(true);
                game.setPhase(GamePhase::MainMenu);
                lobby.menuCursor = 0;
            }
            if (pressed & PSP_CTRL_CROSS) {
                audio.play(Sfx::CardSlide);
                game.startSelectedBlind();
                syncProfileAndSaveRun(true);
                animator.reset();
                animator.syncRoundScore(game.roundScore());
                focusZone = FocusZone::Hand;
                cursorIdx = 0;
                playedWinSfx = false;
            }
            if (pressed & PSP_CTRL_TRIANGLE) {
                if (game.skipCurrentBlind()) {
                    audio.play(Sfx::Coin);
                    syncProfileAndSaveRun(true);
                } else {
                    audio.play(Sfx::Cancel);
                }
            }
        } else {
            if (pressed & PSP_CTRL_START) {
                audio.play(Sfx::Cancel);
                animator.skipScoring();
                syncProfileAndSaveRun(true);
                game.setPhase(GamePhase::MainMenu);
                lobby.menuCursor = 0;
            }

            if (focusZone == FocusZone::Jokers && game.jokers().empty()) {
                focusZone = (game.phase() == GamePhase::Shop) ? FocusZone::Shop : FocusZone::Hand;
                cursorIdx = 0;
            }
            if (focusZone == FocusZone::Consumables && game.consumables().empty()) {
                focusZone = (game.phase() == GamePhase::Shop) ? FocusZone::Shop : FocusZone::Hand;
                cursorIdx = 0;
            }

            const int activeCount = zoneItemCount(game, focusZone);
            if (activeCount > 0) {
                cursorIdx = std::clamp(cursorIdx, 0, activeCount - 1);
            } else {
                cursorIdx = 0;
            }

            if (animator.isScoring()) {
                if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_SQUARE)) {
                    animator.skipScoring();
                }
            } else if (game.phase() == GamePhase::Playing) {
                if (moveLeft && activeCount > 0) { cursorIdx = (cursorIdx + activeCount - 1) % activeCount; audio.play(Sfx::Button); }
                if (moveRight && activeCount > 0) { cursorIdx = (cursorIdx + 1) % activeCount; audio.play(Sfx::Button); }
                if (pressed & PSP_CTRL_UP) {
                    if (focusZone == FocusZone::Hand) {
                        if (!game.consumables().empty()) {
                            focusZone = FocusZone::Consumables;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        } else if (!game.jokers().empty()) {
                            focusZone = FocusZone::Jokers;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        }
                    } else if (focusZone == FocusZone::Consumables && !game.jokers().empty()) {
                        focusZone = FocusZone::Jokers;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    }
                }
                if (pressed & PSP_CTRL_DOWN) {
                    if (focusZone == FocusZone::Jokers && !game.consumables().empty()) {
                        focusZone = FocusZone::Consumables;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    } else if (focusZone != FocusZone::Hand) {
                        focusZone = FocusZone::Hand;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    }
                }

                if (focusZone == FocusZone::Hand) {
                    if (pressed & PSP_CTRL_CROSS) {
                        if (game.toggleSelectCard(cursorIdx)) audio.play(Sfx::CardSelect);
                        else audio.play(Sfx::Cancel);
                    }
                    if (pressed & PSP_CTRL_SQUARE) {
                        if (game.canPlay()) {
                            audio.play(Sfx::CardSlide);
                            const int64_t scoreBefore = game.roundScore();
                            const ScoreBreakdown sb = game.playSelectedHand();
                            ++lobby.profile.totalHandsPlayed;
                            if (sb.totalScore > lobby.profile.bestHandScore) {
                                lobby.profile.bestHandScore = sb.totalScore;
                            }
                            if (game.phase() == GamePhase::RoundWon &&
                                game.ante() >= 8 && game.blindType() == BlindType::Boss &&
                                !recordedAnte8Win) {
                                recordedAnte8Win = true;
                                ++lobby.profile.totalWins;
                                ++lobby.profile.deckWins[static_cast<std::size_t>(game.deckType())];
                            }
                            syncProfileAndSaveRun(true);
                            animator.startScoring(game.lastPlayedCards(), sb, scoreBefore, game.roundScore());
                            cursorIdx = 0;
                        } else {
                            audio.play(Sfx::Cancel);
                        }
                    }
                    if (pressed & PSP_CTRL_TRIANGLE) {
                        if (game.canDiscard()) {
                            audio.play(Sfx::CardSlide);
                            game.discardSelectedHand();
                            syncProfileAndSaveRun(true);
                            cursorIdx = 0;
                        } else {
                            audio.play(Sfx::Cancel);
                        }
                    }
                    if (pressed & PSP_CTRL_LTRIGGER) { game.sortHand(SortMode::ByRank); audio.play(Sfx::CardSlide); }
                    if (pressed & PSP_CTRL_RTRIGGER) { game.sortHand(SortMode::BySuit); audio.play(Sfx::CardSlide); }
                } else if (focusZone == FocusZone::Consumables) {
                    if (pressed & PSP_CTRL_CROSS) {
                        if (game.useConsumable(cursorIdx)) {
                            audio.play(Sfx::Tarot);
                            syncProfileAndSaveRun(true);
                        } else {
                            audio.play(Sfx::Cancel);
                        }
                        if (game.consumables().empty()) {
                            focusZone = FocusZone::Hand;
                            cursorIdx = 0;
                        }
                    }
                    if (pressed & PSP_CTRL_TRIANGLE) {
                        if (game.sellConsumable(cursorIdx)) {
                            audio.play(Sfx::Coin);
                            syncProfileAndSaveRun(true);
                        }
                    }
                } else if (focusZone == FocusZone::Jokers) {
                    if (pressed & PSP_CTRL_LTRIGGER) {
                        if (game.moveJokerLeft(cursorIdx)) { --cursorIdx; audio.play(Sfx::CardSelect); syncProfileAndSaveRun(true); }
                    }
                    if (pressed & PSP_CTRL_RTRIGGER) {
                        if (game.moveJokerRight(cursorIdx)) { ++cursorIdx; audio.play(Sfx::CardSelect); syncProfileAndSaveRun(true); }
                    }
                    if (pressed & PSP_CTRL_TRIANGLE) {
                        if (game.sellJoker(cursorIdx)) { audio.play(Sfx::Coin); syncProfileAndSaveRun(true); }
                    }
                }
            } else if (game.phase() == GamePhase::RoundWon) {
                if (!playedWinSfx) {
                    audio.play(Sfx::Win);
                    playedWinSfx = true;
                }
                if (pressed & PSP_CTRL_CROSS) {
                    audio.play(Sfx::Coin);
                    game.enterShop();
                    syncProfileAndSaveRun(true);
                    focusZone = FocusZone::Shop;
                    cursorIdx = 0;
                }
            } else if (game.phase() == GamePhase::Shop) {
                if (moveLeft && activeCount > 0) { cursorIdx = (cursorIdx + activeCount - 1) % activeCount; audio.play(Sfx::Button); }
                if (moveRight && activeCount > 0) { cursorIdx = (cursorIdx + 1) % activeCount; audio.play(Sfx::Button); }
                if (pressed & PSP_CTRL_UP) {
                    if (focusZone == FocusZone::Shop) {
                        if (!game.jokers().empty()) {
                            focusZone = FocusZone::Jokers;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        } else if (!game.consumables().empty()) {
                            focusZone = FocusZone::Consumables;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        }
                    } else if (focusZone == FocusZone::Jokers && !game.consumables().empty()) {
                        focusZone = FocusZone::Consumables;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    }
                }
                if (pressed & PSP_CTRL_DOWN) {
                    if (focusZone == FocusZone::Consumables && !game.jokers().empty()) {
                        focusZone = FocusZone::Jokers;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    } else if (focusZone != FocusZone::Shop) {
                        focusZone = FocusZone::Shop;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    }
                }

                if (pressed & PSP_CTRL_CROSS) {
                    if (focusZone == FocusZone::Shop) {
                        if (game.buyShopOffer(cursorIdx)) { audio.play(Sfx::Coin); syncProfileAndSaveRun(true); }
                        else audio.play(Sfx::Cancel);
                    } else if (focusZone == FocusZone::Consumables) {
                        if (game.useConsumable(cursorIdx)) { audio.play(Sfx::Tarot); syncProfileAndSaveRun(true); }
                        else audio.play(Sfx::Cancel);
                    }
                }
                if (pressed & PSP_CTRL_TRIANGLE) {
                    if (focusZone == FocusZone::Shop) {
                        if (game.rerollShop()) { audio.play(Sfx::Coin); syncProfileAndSaveRun(true); }
                        else audio.play(Sfx::Cancel);
                    } else if (focusZone == FocusZone::Jokers) {
                        if (game.sellJoker(cursorIdx)) { audio.play(Sfx::Coin); syncProfileAndSaveRun(true); }
                    } else if (focusZone == FocusZone::Consumables) {
                        if (game.sellConsumable(cursorIdx)) { audio.play(Sfx::Coin); syncProfileAndSaveRun(true); }
                    }
                }
                if (focusZone == FocusZone::Jokers) {
                    if (pressed & PSP_CTRL_LTRIGGER) {
                        if (game.moveJokerLeft(cursorIdx)) { --cursorIdx; audio.play(Sfx::CardSelect); syncProfileAndSaveRun(true); }
                    }
                    if (pressed & PSP_CTRL_RTRIGGER) {
                        if (game.moveJokerRight(cursorIdx)) { ++cursorIdx; audio.play(Sfx::CardSelect); syncProfileAndSaveRun(true); }
                    }
                }
                if (pressed & PSP_CTRL_SQUARE) {
                    audio.play(Sfx::Button);
                    game.openBlindSelectForNext();
                    syncProfileAndSaveRun(true);
                    animator.reset();
                    animator.syncRoundScore(game.roundScore());
                    focusZone = FocusZone::Hand;
                    cursorIdx = 0;
                }
            } else if (game.phase() == GamePhase::GameOver) {
                if (pressed & PSP_CTRL_CROSS) {
                    audio.play(Sfx::Button);
                    const uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ SDL_GetTicks();
                    game.startNewRun(seed, game.deckType(), true);
                    ++lobby.profile.totalRuns;
                    recordedAnte8Win = false;
                    syncProfileAndSaveRun(true);
                    animator.reset();
                    animator.syncRoundScore(game.roundScore());
                    focusZone = FocusZone::Hand;
                    cursorIdx = 0;
                }
                if (pressed & PSP_CTRL_CIRCLE) {
                    audio.play(Sfx::Cancel);
                    game.setPhase(GamePhase::MainMenu);
                    lobby.menuCursor = 0;
                }
            }
        }

        animator.syncRoundScore(game.roundScore());
        const bool allowHandCursor = (game.phase() == GamePhase::Playing &&
                                      focusZone == FocusZone::Hand &&
                                      !animator.isScoring());
        animator.update(dt, game.hand(), cursorIdx, allowHandCursor, &audio);

        gameRenderer.render(game, animator, focusZone, cursorIdx, lobby);
        SDL_RenderPresent(sdlRenderer);
    }

    audio.shutdown();
    assets.unload();
    SDL_DestroyRenderer(sdlRenderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();

    return 0;
}
