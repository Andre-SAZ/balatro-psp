#include "core/game_state.hpp"
#include "core/localization.hpp"
#include "core/ra_state.hpp"
#include "core/save_manager.hpp"
#include "platform/native_save.hpp"
#include "ui/animator.hpp"
#include "ui/assets.hpp"
#include "ui/audio.hpp"
#include "ui/renderer.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <pspctrl.h>
#include <pspkernel.h>
#include <psppower.h>

#include <algorithm>
#include <ctime>

using namespace balatro;
using namespace balatro::ui;

#if defined(__psp__) || defined(PSP)
extern "C" volatile balatro::RAState g_balatroRAState;
#else
extern "C" {
__attribute__((used)) volatile balatro::RAState g_balatroRAState{};
}
#endif

namespace {

volatile bool gPspExitRequested = false;

int pspExitCallback(int arg1, int arg2, void* common) {
    (void)arg1;
    (void)arg2;
    (void)common;
    gPspExitRequested = true;
    return 0;
}

int pspCallbackThread(SceSize args, void* argp) {
    (void)args;
    (void)argp;
    const int cbid = sceKernelCreateCallback("BalatroExitCallback", pspExitCallback, nullptr);
    if (cbid >= 0) {
        sceKernelRegisterExitCallback(cbid);
    }
    sceKernelSleepThreadCB();
    return 0;
}

void setupPspExitCallback() {
    const int thid = sceKernelCreateThread("balatro_exit_cb", pspCallbackThread, 0x11, 0xFA0, 0, nullptr);
    if (thid >= 0) {
        sceKernelStartThread(thid, 0, nullptr);
    }
}

int zoneItemCount(const GameState& game, FocusZone zone) {
    switch (zone) {
        case FocusZone::Hand:        return static_cast<int>(game.hand().size());
        case FocusZone::Jokers:      return static_cast<int>(game.jokers().size());
        case FocusZone::Consumables: return static_cast<int>(game.consumables().size());
        case FocusZone::Shop:        return static_cast<int>(game.shopOffers().size());
        case FocusZone::ShopExtras:  return 1 + static_cast<int>(game.shopPacks().size());
    }
    return 0;
}
} // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    setupPspExitCallback();
    scePowerSetClockFrequency(333, 333, 166);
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

    SaveManager legacySaveMgr("save");

    GameRenderer gameRenderer(sdlRenderer, assets);
    UIAnimator animator;

    GameState game;
    game.setPhase(GamePhase::MainMenu);

    LobbyUIState lobby{};
    lobby.profileSlot = 0;
    lobby.profile.language = static_cast<uint8_t>(Localization::detectSystemLanguage());

    auto showToast = [&](const std::string& msg, float seconds = 2.6f) {
        lobby.toast = msg;
        lobby.toastUntil = animator.time() + seconds;
    };

    auto applyActiveProfileSettings = [&]() {
        static constexpr float kInitSpeeds[3] = {1.0f, 2.0f, 4.0f};
        lobby.pause.speedLevel = std::clamp<int>(lobby.profile.speedLevel, 0, 2);
        animator.setSpeedMultiplier(kInitSpeeds[lobby.pause.speedLevel]);
        audio.setMusicVolume(lobby.profile.musicVolume);
        audio.setSfxVolume(lobby.profile.sfxVolume);
        lobby.pause.musicVolume = audio.musicVolume();
        lobby.pause.sfxVolume = audio.sfxVolume();
        lobby.pause.muted = audio.isMuted();
        Localization::instance().setLanguage(static_cast<Language>(lobby.profile.language));
        assets.clearTextCache();
    };

    // One-time import of legacy pre-v1.3 saves from local save/ folder
    bool legacyImported = false;
    std::string pendingImportedRunBlob;
    {
        const int legSlot = legacySaveMgr.loadActiveSlot();
        legacySaveMgr.setActiveSlot(legSlot);
        if (legacySaveMgr.hasProfileInSlot(legSlot) || legacySaveMgr.hasRunSave()) {
            const uint8_t detectedLang = lobby.profile.language;
            legacySaveMgr.loadProfile(lobby.profile);
            if (lobby.profile.language == 0 && detectedLang != 0) {
                lobby.profile.language = detectedLang;
            }
            GameState tmpRun;
            if (legacySaveMgr.loadRun(tmpRun)) {
                pendingImportedRunBlob = SaveManager::encodeRun(tmpRun);
            }
            lobby.profileSlot = std::clamp(legSlot, 0, kNativeSlotCount - 1);
            legacyImported = true;
            lobby.unsaved = true;
        }
    }
    applyActiveProfileSettings();
    if (legacyImported) {
        showToast(tr("ui.toast_legacy_imported", "Legacy save imported! Use SAVE to store in PSP/SAVEDATA"), 4.0f);
    }

    // Update profile stats/discoveries in memory only (no autosave to disk!)
    auto syncProfileAndSaveRun = [&](bool /*saveMidRun*/) {
        if (!game.isSeeded()) {
            if (game.ante() > lobby.profile.bestAnte) {
                lobby.profile.bestAnte = game.ante();
            }
            for (const auto& j : game.jokers()) {
                lobby.profile.markJokerDiscovered(j.id);
            }
            for (const auto cid : game.consumables()) {
                lobby.profile.markConsumableDiscovered(cid);
            }
        }
        lobby.unsaved = true;
    };

    auto toggleUnlockAllWithGuard = [&]() {
        if (!lobby.profile.unlockAll && !lobby.profile.areAchievementsDisabled() && !lobby.confirmUnlockAll) {
            lobby.confirmUnlockAll = true;
            audio.play(Sfx::Cancel);
            return;
        }
        lobby.confirmUnlockAll = false;
        lobby.profile.setUnlockAll(!lobby.profile.unlockAll);
        lobby.unsaved = true;
        audio.play(Sfx::Tarot);
    };

    FocusZone focusZone = FocusZone::Hand;
    int cursorIdx = 0;
    SceCtrlData pad{};
    unsigned int prevButtons = 0;
    int analogCooldown = 0;
    bool running = true;
    bool playedWinSfx = false;
    int lastCashOutRevealed = 0;
    bool recordedAnte8Win = false;
    uint8_t raSessionWins = 0;
    uint32_t raFrameCounter = 0;
    std::string seedBeforeEdit;

    int prevMoney = game.money();
    Uint32 prevTicks = SDL_GetTicks();

    auto resyncInputAndClock = [&]() {
        sceCtrlPeekBufferPositive(&pad, 1);
        prevButtons = pad.Buttons;
        prevTicks = SDL_GetTicks();
    };

    auto doManualSave = [&]() {
        std::string runBlob = SaveManager::encodeRun(game);
        if (runBlob.empty() && !pendingImportedRunBlob.empty()) {
            runBlob = pendingImportedRunBlob;
        }
        const std::string slotBlob = SaveManager::encodeSlot(lobby.profile, runBlob);

        std::string title;
        std::string detail;
        if (!runBlob.empty() && game.phase() != GamePhase::MainMenu) {
            title = "Ante " + std::to_string(game.ante()) + " - $" + std::to_string(game.money()) +
                    " (" + getDeckDef(game.deckType()).name + ")";
            detail = "Round " + std::to_string(game.roundNumber()) +
                     " | Wins: " + std::to_string(lobby.profile.totalWins) +
                     " | Jokers: " + std::to_string(lobby.profile.discoveredJokerCount()) + "/150";
        } else {
            title = "Profile - " + std::to_string(lobby.profile.totalWins) + " Wins";
            detail = "Best Ante: " + std::to_string(lobby.profile.bestAnte) +
                     " | Jokers: " + std::to_string(lobby.profile.discoveredJokerCount()) + "/150";
        }

        const NativeSaveResult res = nativeSaveDialog(slotBlob, title, detail, lobby.profileSlot);
        resyncInputAndClock();
        if (res == NativeSaveResult::Ok) {
            lobby.unsaved = false;
            pendingImportedRunBlob.clear();
            if (legacyImported) {
                for (int s = 0; s < SaveManager::kSlotCount; ++s) {
                    legacySaveMgr.deleteSlot(s);
                }
                legacyImported = false;
            }
            lobby.pause.open = false;
            audio.play(Sfx::Tarot);
            showToast(std::string(tr("ui.toast_saved", "Saved to Slot")) + " P" + std::to_string(lobby.profileSlot + 1) + "!");
        } else if (res == NativeSaveResult::Cancelled) {
            audio.play(Sfx::Cancel);
            showToast(tr("ui.toast_save_cancelled", "Save cancelled"));
        } else {
            audio.play(Sfx::Cancel);
            showToast(tr("ui.toast_save_failed", "Save failed!"));
        }
    };

    auto doManualLoad = [&]() {
        std::string slotBlob;
        const NativeSaveResult res = nativeLoadDialog(slotBlob, lobby.profileSlot);
        resyncInputAndClock();
        if (res == NativeSaveResult::Ok) {
            ProfileData loadedProf{};
            GameState loadedGame;
            std::string loadedRunBlob;
            bool hasRun = false;
            if (SaveManager::decodeSlot(slotBlob, loadedProf, loadedGame, loadedRunBlob, hasRun)) {
                lobby.profile = loadedProf;
                applyActiveProfileSettings();
                pendingImportedRunBlob.clear();
                legacyImported = false;
                lobby.unsaved = false;
                lobby.pause.open = false;
                lobby.runInfo.open = false;
                lobby.optionsOpen = false;
                lobby.githubOpen = false;
                if (hasRun) {
                    game = loadedGame;
                    animator.reset();
                    animator.syncRoundScore(game.roundScore());
                    prevMoney = game.money();
                    focusZone = (game.phase() == GamePhase::Shop) ? FocusZone::Shop : FocusZone::Hand;
                    cursorIdx = 0;
                    playedWinSfx = (game.phase() == GamePhase::RoundWon || game.phase() == GamePhase::Victory);
                    recordedAnte8Win = (game.phase() == GamePhase::Victory || game.endlessMode());
                    showToast(std::string(tr("ui.toast_loaded", "Loaded Slot")) + " P" + std::to_string(lobby.profileSlot + 1) + "!");
                } else {
                    game.setPhase(GamePhase::MainMenu);
                    lobby.menuCursor = 0;
                    showToast(std::string(tr("ui.toast_profile_loaded", "Profile Loaded")) + " (P" + std::to_string(lobby.profileSlot + 1) + ")");
                }
                audio.play(Sfx::Tarot);
            } else {
                audio.play(Sfx::Cancel);
                showToast(tr("ui.toast_corrupted", "Corrupted save data!"));
            }
        } else if (res == NativeSaveResult::Cancelled) {
            audio.play(Sfx::Cancel);
        } else {
            audio.play(Sfx::Cancel);
            showToast(tr("ui.toast_load_failed", "No save found / Load failed"));
        }
    };

    while (running && !gPspExitRequested) {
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

        if ((pressed & PSP_CTRL_SELECT) && game.phase() != GamePhase::DeckSelect) {
            audio.toggleMute();
            lobby.pause.muted = audio.isMuted();
        }

        if (analogCooldown > 0) --analogCooldown;
        const bool analogLeft = (pad.Lx < 64 && analogCooldown == 0);
        const bool analogRight = (pad.Lx > 192 && analogCooldown == 0);
        const bool analogUp = (pad.Ly < 64 && analogCooldown == 0);
        const bool analogDown = (pad.Ly > 192 && analogCooldown == 0);
        const bool moveLeft = (pressed & PSP_CTRL_LEFT) || analogLeft;
        const bool moveRight = (pressed & PSP_CTRL_RIGHT) || analogRight;
        const bool moveUp = (pressed & PSP_CTRL_UP) || analogUp;
        const bool moveDown = (pressed & PSP_CTRL_DOWN) || analogDown;
        if (analogLeft || analogRight || analogUp || analogDown) analogCooldown = 10;

        const GamePhase phase = game.phase();
        const bool inRunPhase = (phase == GamePhase::BlindSelect || phase == GamePhase::Playing ||
                                 phase == GamePhase::RoundWon || phase == GamePhase::Shop ||
                                 phase == GamePhase::BoosterPack || phase == GamePhase::Victory ||
                                 phase == GamePhase::GameOver);

        if (inRunPhase && lobby.pause.open) {
            constexpr int kPauseRows = 10;
            static constexpr float kSpeedMults[3] = {1.0f, 2.0f, 4.0f};
            if (pressed & (PSP_CTRL_START | PSP_CTRL_CIRCLE)) {
                audio.play(Sfx::Cancel);
                lobby.pause.open = false;
            } else if (moveUp) {
                lobby.pause.cursor = (lobby.pause.cursor + kPauseRows - 1) % kPauseRows;
                audio.play(Sfx::Button);
            } else if (moveDown) {
                lobby.pause.cursor = (lobby.pause.cursor + 1) % kPauseRows;
                audio.play(Sfx::Button);
            } else if (moveLeft || moveRight) {
                const int dir = moveRight ? 1 : -1;
                if (lobby.pause.cursor == 1) {
                    lobby.pause.speedLevel = (lobby.pause.speedLevel + 3 + dir) % 3;
                    lobby.profile.speedLevel = static_cast<uint8_t>(lobby.pause.speedLevel);
                    animator.setSpeedMultiplier(kSpeedMults[lobby.pause.speedLevel]);
                    lobby.unsaved = true;
                    audio.play(Sfx::Button);
                } else if (lobby.pause.cursor == 2) {
                    audio.setMusicVolume(audio.musicVolume() + dir * 10);
                    lobby.pause.musicVolume = audio.musicVolume();
                    lobby.profile.musicVolume = static_cast<uint8_t>(audio.musicVolume());
                    lobby.pause.muted = audio.isMuted();
                    lobby.unsaved = true;
                    audio.play(Sfx::Button);
                } else if (lobby.pause.cursor == 3) {
                    audio.setSfxVolume(audio.sfxVolume() + dir * 10);
                    lobby.pause.sfxVolume = audio.sfxVolume();
                    lobby.profile.sfxVolume = static_cast<uint8_t>(audio.sfxVolume());
                    lobby.pause.muted = audio.isMuted();
                    lobby.unsaved = true;
                    audio.play(Sfx::Button);
                } else if (lobby.pause.cursor == 4) {
                    lobby.profile.highContrastCards = !lobby.profile.highContrastCards;
                    lobby.unsaved = true;
                    audio.play(Sfx::CardSelect);
                }
            } else if (pressed & PSP_CTRL_CROSS) {
                if (lobby.pause.cursor == 0) {
                    audio.play(Sfx::Button);
                    lobby.pause.open = false;
                } else if (lobby.pause.cursor == 1) {
                    lobby.pause.speedLevel = (lobby.pause.speedLevel + 1) % 3;
                    lobby.profile.speedLevel = static_cast<uint8_t>(lobby.pause.speedLevel);
                    animator.setSpeedMultiplier(kSpeedMults[lobby.pause.speedLevel]);
                    lobby.unsaved = true;
                    audio.play(Sfx::Button);
                } else if (lobby.pause.cursor == 2) {
                    audio.setMusicVolume((audio.musicVolume() + 20) % 120);
                    lobby.pause.musicVolume = audio.musicVolume();
                    lobby.profile.musicVolume = static_cast<uint8_t>(audio.musicVolume());
                    lobby.pause.muted = audio.isMuted();
                    lobby.unsaved = true;
                    audio.play(Sfx::Button);
                } else if (lobby.pause.cursor == 3) {
                    audio.setSfxVolume((audio.sfxVolume() + 20) % 120);
                    lobby.pause.sfxVolume = audio.sfxVolume();
                    lobby.profile.sfxVolume = static_cast<uint8_t>(audio.sfxVolume());
                    lobby.pause.muted = audio.isMuted();
                    lobby.unsaved = true;
                    audio.play(Sfx::Button);
                } else if (lobby.pause.cursor == 4) {
                    lobby.profile.highContrastCards = !lobby.profile.highContrastCards;
                    lobby.unsaved = true;
                    audio.play(Sfx::CardSelect);
                } else if (lobby.pause.cursor == 5) {
                    doManualSave();
                } else if (lobby.pause.cursor == 6) {
                    doManualLoad();
                } else if (lobby.pause.cursor == 7) {
                    audio.play(Sfx::Button);
                    lobby.pause.open = false;
                    lobby.runInfo.open = false;
                    const uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ SDL_GetTicks();
                    game.startNewRun(seed, game.deckType(), true, game.stake(), game.challenge());
                    ++lobby.profile.totalRuns;
                    recordedAnte8Win = false;
                    syncProfileAndSaveRun(true);
                    animator.reset();
                    animator.syncRoundScore(game.roundScore());
                    focusZone = FocusZone::Hand;
                    cursorIdx = 0;
                    playedWinSfx = false;
                } else if (lobby.pause.cursor == 8) {
                    audio.play(Sfx::Cancel);
                    lobby.pause.open = false;
                    lobby.runInfo.open = false;
                    animator.skipScoring();
                    game.setPhase(GamePhase::MainMenu);
                    lobby.menuCursor = 0;
                } else if (lobby.pause.cursor == 9) {
                    audio.play(Sfx::Cancel);
                    lobby.pause.open = false;
                    lobby.runInfo.open = false;
                    animator.skipScoring();
                    running = false;
                }
            }
        } else if (inRunPhase && lobby.runInfo.open) {
            if (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_START)) {
                audio.play(Sfx::Cancel);
                lobby.runInfo.open = false;
            } else if ((pressed & PSP_CTRL_LTRIGGER) || moveLeft) {
                lobby.runInfo.tab = (lobby.runInfo.tab + 2) % 3;
                audio.play(Sfx::Button);
            } else if ((pressed & PSP_CTRL_RTRIGGER) || moveRight) {
                lobby.runInfo.tab = (lobby.runInfo.tab + 1) % 3;
                audio.play(Sfx::Button);
            } else if (lobby.runInfo.tab == 1 && ((pressed & PSP_CTRL_CROSS) || moveUp || moveDown)) {
                lobby.runInfo.showFullDeck = !lobby.runInfo.showFullDeck;
                audio.play(Sfx::CardSelect);
            }
        } else if (phase == GamePhase::MainMenu) {
            if (lobby.optionsOpen) {
                constexpr int kOptRows = 8;
                static constexpr float kSpeedMults[3] = {1.0f, 2.0f, 4.0f};
                if (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_START)) {
                    audio.play(Sfx::Cancel);
                    lobby.optionsOpen = false;
                    lobby.confirmResetProfile = false;
                    lobby.confirmUnlockAll = false;
                } else if (moveUp) {
                    lobby.optionsCursor = (lobby.optionsCursor + kOptRows - 1) % kOptRows;
                    lobby.confirmResetProfile = false;
                    lobby.confirmUnlockAll = false;
                    audio.play(Sfx::Button);
                } else if (moveDown) {
                    lobby.optionsCursor = (lobby.optionsCursor + 1) % kOptRows;
                    lobby.confirmResetProfile = false;
                    lobby.confirmUnlockAll = false;
                    audio.play(Sfx::Button);
                } else if (moveLeft || moveRight) {
                    const int dir = moveRight ? 1 : -1;
                    if (lobby.optionsCursor == 0) {
                        lobby.pause.speedLevel = (lobby.pause.speedLevel + 3 + dir) % 3;
                        lobby.profile.speedLevel = static_cast<uint8_t>(lobby.pause.speedLevel);
                        animator.setSpeedMultiplier(kSpeedMults[lobby.pause.speedLevel]);
                        lobby.unsaved = true;
                        audio.play(Sfx::Button);
                    } else if (lobby.optionsCursor == 1) {
                        audio.setMusicVolume(audio.musicVolume() + dir * 10);
                        lobby.pause.musicVolume = audio.musicVolume();
                        lobby.profile.musicVolume = static_cast<uint8_t>(audio.musicVolume());
                        lobby.pause.muted = audio.isMuted();
                        lobby.unsaved = true;
                        audio.play(Sfx::Button);
                    } else if (lobby.optionsCursor == 2) {
                        audio.setSfxVolume(audio.sfxVolume() + dir * 10);
                        lobby.pause.sfxVolume = audio.sfxVolume();
                        lobby.profile.sfxVolume = static_cast<uint8_t>(audio.sfxVolume());
                        lobby.pause.muted = audio.isMuted();
                        lobby.unsaved = true;
                        audio.play(Sfx::Button);
                    } else if (lobby.optionsCursor == 3) {
                        lobby.profile.highContrastCards = !lobby.profile.highContrastCards;
                        lobby.unsaved = true;
                        audio.play(Sfx::CardSelect);
                    } else if (lobby.optionsCursor == 4) {
                        const int langCount = static_cast<int>(Language::Count);
                        const int nextLang = (static_cast<int>(lobby.profile.language) + langCount + dir) % langCount;
                        lobby.profile.language = static_cast<uint8_t>(nextLang);
                        Localization::instance().setLanguage(static_cast<Language>(nextLang));
                        assets.clearTextCache();
                        lobby.unsaved = true;
                        audio.play(Sfx::CardSelect);
                    } else if (lobby.optionsCursor == 5) {
                        toggleUnlockAllWithGuard();
                    }
                } else if (pressed & PSP_CTRL_CROSS) {
                    if (lobby.optionsCursor == 0) {
                        lobby.pause.speedLevel = (lobby.pause.speedLevel + 1) % 3;
                        lobby.profile.speedLevel = static_cast<uint8_t>(lobby.pause.speedLevel);
                        animator.setSpeedMultiplier(kSpeedMults[lobby.pause.speedLevel]);
                        lobby.unsaved = true;
                        audio.play(Sfx::Button);
                    } else if (lobby.optionsCursor == 1) {
                        audio.setMusicVolume((audio.musicVolume() + 20) % 120);
                        lobby.pause.musicVolume = audio.musicVolume();
                        lobby.profile.musicVolume = static_cast<uint8_t>(audio.musicVolume());
                        lobby.pause.muted = audio.isMuted();
                        lobby.unsaved = true;
                        audio.play(Sfx::Button);
                    } else if (lobby.optionsCursor == 2) {
                        audio.setSfxVolume((audio.sfxVolume() + 20) % 120);
                        lobby.pause.sfxVolume = audio.sfxVolume();
                        lobby.profile.sfxVolume = static_cast<uint8_t>(audio.sfxVolume());
                        lobby.pause.muted = audio.isMuted();
                        lobby.unsaved = true;
                        audio.play(Sfx::Button);
                    } else if (lobby.optionsCursor == 3) {
                        lobby.profile.highContrastCards = !lobby.profile.highContrastCards;
                        lobby.unsaved = true;
                        audio.play(Sfx::CardSelect);
                    } else if (lobby.optionsCursor == 4) {
                        const int langCount = static_cast<int>(Language::Count);
                        const int nextLang = (static_cast<int>(lobby.profile.language) + 1) % langCount;
                        lobby.profile.language = static_cast<uint8_t>(nextLang);
                        Localization::instance().setLanguage(static_cast<Language>(nextLang));
                        assets.clearTextCache();
                        lobby.unsaved = true;
                        audio.play(Sfx::CardSelect);
                    } else if (lobby.optionsCursor == 5) {
                        toggleUnlockAllWithGuard();
                    } else if (lobby.optionsCursor == 6) {
                        if (!lobby.confirmResetProfile) {
                            lobby.confirmResetProfile = true;
                            audio.play(Sfx::Cancel);
                        } else {
                            const bool keepHC = lobby.profile.highContrastCards;
                            const uint8_t keepLang = lobby.profile.language;
                            lobby.profile = ProfileData{};
                            lobby.profile.speedLevel = static_cast<uint8_t>(lobby.pause.speedLevel);
                            lobby.profile.musicVolume = static_cast<uint8_t>(audio.musicVolume());
                            lobby.profile.sfxVolume = static_cast<uint8_t>(audio.sfxVolume());
                            lobby.profile.highContrastCards = keepHC;
                            lobby.profile.language = keepLang;
                            pendingImportedRunBlob.clear();
                            lobby.unsaved = true;
                            lobby.confirmResetProfile = false;
                            lobby.confirmUnlockAll = false;
                            audio.play(Sfx::Tarot);
                            showToast(tr("ui.toast_profile_reset", "Profile reset in memory (use SAVE to overwrite slot)"));
                        }
                    } else if (lobby.optionsCursor == 7) {
                        lobby.optionsOpen = false;
                        lobby.confirmResetProfile = false;
                        lobby.confirmUnlockAll = false;
                        audio.play(Sfx::Button);
                    }
                }
            } else if (lobby.githubOpen) {
                if (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_CROSS | PSP_CTRL_START)) {
                    audio.play(Sfx::Cancel);
                    lobby.githubOpen = false;
                }
            } else {
                constexpr int menuCount = 6; // -1=SAVE, 0=LOAD, 1=NEW, 2=OPTIONS, 3=QUIT, 4=COLL, 5=GitHub
                lobby.menuCursor = std::clamp(lobby.menuCursor, -1, menuCount - 1);

                if (pressed & PSP_CTRL_START) {
                    running = false;
                }
                if (pressed & PSP_CTRL_TRIANGLE) {
                    doManualSave();
                }
                if (moveLeft) {
                    lobby.menuCursor = (lobby.menuCursor <= -1) ? (menuCount - 1) : (lobby.menuCursor - 1);
                    audio.play(Sfx::Button);
                }
                if (moveRight) {
                    lobby.menuCursor = (lobby.menuCursor >= menuCount - 1) ? -1 : (lobby.menuCursor + 1);
                    audio.play(Sfx::Button);
                }
                if (pressed & PSP_CTRL_CROSS) {
                    audio.play(Sfx::Button);
                    if (lobby.menuCursor == -1) {
                        doManualSave();
                    } else if (lobby.menuCursor == 0) {
                        doManualLoad();
                    } else if (lobby.menuCursor == 1) {
                        game.setPhase(GamePhase::DeckSelect);
                    } else if (lobby.menuCursor == 2) {
                        lobby.optionsOpen = true;
                        lobby.optionsCursor = 0;
                        lobby.confirmResetProfile = false;
                    } else if (lobby.menuCursor == 3) {
                        running = false;
                    } else if (lobby.menuCursor == 4) {
                        lobby.collectionTab = 0;
                        lobby.collectionCursor = 0;
                        game.setPhase(GamePhase::Collection);
                    } else {
                        lobby.githubOpen = true;
                    }
                }
            }
        } else if (phase == GamePhase::DeckSelect) {
            if (lobby.editingSeed) {
                static constexpr const char kSeedAlpha[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
                if (lobby.customSeed.size() != 8) lobby.customSeed = "BALATRO1";
                if (moveLeft) { lobby.seedCharIdx = (lobby.seedCharIdx + 7) % 8; audio.play(Sfx::Button); }
                if (moveRight) { lobby.seedCharIdx = (lobby.seedCharIdx + 1) % 8; audio.play(Sfx::Button); }
                if (moveUp || moveDown) {
                    const char cur = lobby.customSeed[lobby.seedCharIdx];
                    int idx = 0;
                    for (int k = 0; k < 36; ++k) { if (kSeedAlpha[k] == cur) { idx = k; break; } }
                    idx = (idx + (moveUp ? 1 : 35)) % 36;
                    lobby.customSeed[lobby.seedCharIdx] = kSeedAlpha[idx];
                    audio.play(Sfx::CardSelect);
                }
                if (pressed & PSP_CTRL_SQUARE) {
                    lobby.customSeed.clear();
                    lobby.editingSeed = false;
                    audio.play(Sfx::Button);
                }
                if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_TRIANGLE)) {
                    lobby.editingSeed = false;
                    audio.play(Sfx::Button);
                }
                if (pressed & PSP_CTRL_CIRCLE) {
                    lobby.customSeed = seedBeforeEdit;
                    lobby.editingSeed = false;
                    audio.play(Sfx::Cancel);
                }
            } else {
                if (pressed & PSP_CTRL_LTRIGGER) {
                    lobby.challengeMode = false;
                    audio.play(Sfx::Button);
                }
                if (pressed & PSP_CTRL_RTRIGGER) {
                    lobby.challengeMode = true;
                    audio.play(Sfx::Button);
                }
                if (pressed & PSP_CTRL_SELECT) {
                    toggleUnlockAllWithGuard();
                } else if (moveLeft || moveRight || moveUp || moveDown || (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_CROSS | PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER))) {
                    lobby.confirmUnlockAll = false;
                }
                if (pressed & PSP_CTRL_TRIANGLE) {
                    seedBeforeEdit = lobby.customSeed;
                    lobby.editingSeed = true;
                    lobby.seedCharIdx = 0;
                    if (lobby.customSeed.empty()) lobby.customSeed = "BALATRO1";
                    audio.play(Sfx::Button);
                }
                if (!lobby.challengeMode) {
                    const int deckCount = static_cast<int>(DeckType::Count);
                    const int stakeCount = static_cast<int>(StakeId::Count);
                    bool deckChanged = false;
                    if (moveLeft) { lobby.deckCursor = (lobby.deckCursor + deckCount - 1) % deckCount; deckChanged = true; audio.play(Sfx::CardSelect); }
                    if (moveRight) { lobby.deckCursor = (lobby.deckCursor + 1) % deckCount; deckChanged = true; audio.play(Sfx::CardSelect); }
                    if (deckChanged && !lobby.profile.unlockAll) {
                        const int maxUnl = std::min(stakeCount - 1,
                            static_cast<int>(lobby.profile.deckMaxStake[static_cast<std::size_t>(lobby.deckCursor)]));
                        lobby.stakeCursor = std::clamp(lobby.stakeCursor, 0, maxUnl);
                    }
                    if (moveUp) { lobby.stakeCursor = (lobby.stakeCursor + stakeCount - 1) % stakeCount; audio.play(Sfx::Button); }
                    if (moveDown) { lobby.stakeCursor = (lobby.stakeCursor + 1) % stakeCount; audio.play(Sfx::Button); }
                } else {
                    const int chalCount = static_cast<int>(ChallengeId::Count) - 1;
                    if (moveLeft) { lobby.challengeCursor = ((lobby.challengeCursor - 2 + chalCount) % chalCount) + 1; audio.play(Sfx::CardSelect); }
                    if (moveRight) { lobby.challengeCursor = (lobby.challengeCursor % chalCount) + 1; audio.play(Sfx::CardSelect); }
                }
                if (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_START)) {
                    audio.play(Sfx::Cancel);
                    game.setPhase(GamePhase::MainMenu);
                }
                if (pressed & PSP_CTRL_CROSS) {
                    const DeckType dt = lobby.challengeMode ? DeckType::Red : static_cast<DeckType>(lobby.deckCursor);
                    const StakeId st = lobby.challengeMode ? StakeId::White : static_cast<StakeId>(lobby.stakeCursor);
                    const ChallengeId ch = lobby.challengeMode ? static_cast<ChallengeId>(lobby.challengeCursor) : ChallengeId::None;
                    const bool canStart = lobby.challengeMode
                        ? lobby.profile.areChallengesUnlocked()
                        : (lobby.profile.isDeckUnlocked(dt) && lobby.profile.isStakeUnlocked(dt, st));
                    if (!canStart) {
                        audio.play(Sfx::Cancel);
                    } else {
                        audio.play(Sfx::Button);
                        const bool hasCustom = !lobby.customSeed.empty();
                        const uint32_t seed = hasCustom
                            ? GameState::hashSeedText(lobby.customSeed)
                            : (static_cast<uint32_t>(std::time(nullptr)) ^ SDL_GetTicks());
                        game.startNewRun(seed, dt, true, st, ch, hasCustom ? lobby.customSeed : "");
                        ++lobby.profile.totalRuns;
                        recordedAnte8Win = false;
                        syncProfileAndSaveRun(true);
                        animator.reset();
                        animator.syncRoundScore(game.roundScore());
                        focusZone = FocusZone::Hand;
                        cursorIdx = 0;
                    }
                }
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
            if (moveUp) {
                if (lobby.collectionCursor >= 10) { lobby.collectionCursor -= 10; audio.play(Sfx::CardSelect); }
            }
            if (moveDown) {
                if (lobby.collectionCursor + 10 < total) { lobby.collectionCursor += 10; audio.play(Sfx::CardSelect); }
            }
            if (pressed & PSP_CTRL_SQUARE) {
                if (total > 20) {
                    const int curPage = lobby.collectionCursor / 20;
                    const int totalPages = (total + 19) / 20;
                    lobby.collectionCursor = ((curPage + 1) % totalPages) * 20;
                    audio.play(Sfx::Button);
                }
            }
            if (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_START)) {
                audio.play(Sfx::Cancel);
                game.setPhase(GamePhase::MainMenu);
            }
        } else {
            if (pressed & PSP_CTRL_START) {
                audio.play(Sfx::Button);
                lobby.pause.open = true;
                lobby.pause.cursor = 0;
                lobby.pause.musicVolume = audio.musicVolume();
                lobby.pause.sfxVolume = audio.sfxVolume();
                lobby.pause.muted = audio.isMuted();
            } else if ((pressed & PSP_CTRL_CIRCLE) && !lobby.traySelected && !lobby.handMoveMode && !animator.isScoring() &&
                       game.phase() != GamePhase::GameOver && game.phase() != GamePhase::Victory) {
                audio.play(Sfx::Button);
                lobby.runInfo.open = true;
                lobby.runInfo.showFullDeck = (game.phase() != GamePhase::Playing);
            }

            if (game.phase() != GamePhase::BoosterPack) {
                if (focusZone == FocusZone::Jokers && game.jokers().empty()) {
                    focusZone = (game.phase() == GamePhase::Shop) ? FocusZone::Shop : FocusZone::Hand;
                    cursorIdx = 0;
                    lobby.traySelected = false;
                }
                if (focusZone == FocusZone::Consumables && game.consumables().empty()) {
                    focusZone = (game.phase() == GamePhase::Shop) ? FocusZone::Shop : FocusZone::Hand;
                    cursorIdx = 0;
                    lobby.traySelected = false;
                }
            } else {
                // Inside a Booster Pack:
                // FocusZone::Shop = pack choices, FocusZone::Hand = temporary pack hand (Arcana/Spectral),
                // FocusZone::Jokers/Consumables = owned trays
                if (focusZone == FocusZone::Hand && !game.packHasHand()) {
                    focusZone = FocusZone::Shop;
                    cursorIdx = 0;
                }
                if (focusZone != FocusZone::Shop && focusZone != FocusZone::Hand &&
                    focusZone != FocusZone::Jokers && focusZone != FocusZone::Consumables) {
                    focusZone = FocusZone::Shop;
                    lobby.traySelected = false;
                }
                if ((focusZone == FocusZone::Jokers && game.jokers().empty()) ||
                    (focusZone == FocusZone::Consumables && game.consumables().empty())) {
                    focusZone = FocusZone::Shop;
                    cursorIdx = 0;
                    lobby.traySelected = false;
                }
            }
            if (focusZone != FocusZone::Jokers && focusZone != FocusZone::Consumables) {
                lobby.traySelected = false;
                lobby.trayMoved = false;
            }
            if (focusZone != FocusZone::Hand ||
                (game.phase() != GamePhase::Playing && !(game.phase() == GamePhase::BoosterPack && game.packHasHand()))) {
                lobby.handMoveMode = false;
            }

            const bool packTrayFocus = (game.phase() == GamePhase::BoosterPack &&
                                        (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables));
            const bool packHandFocus = (game.phase() == GamePhase::BoosterPack &&
                                        focusZone == FocusZone::Hand && game.packHasHand());
            const int activeCount = (game.phase() == GamePhase::BoosterPack && !packTrayFocus && !packHandFocus)
                                        ? static_cast<int>(game.packChoices().size())
                                        : zoneItemCount(game, focusZone);
            if (activeCount > 0) {
                cursorIdx = std::clamp(cursorIdx, 0, activeCount - 1);
            } else {
                cursorIdx = 0;
            }

            auto handleTrayFocusInput = [&](FocusZone downZone) {
                if (!lobby.traySelected) {
                    if (moveLeft && activeCount > 0) {
                        if (focusZone == FocusZone::Consumables && cursorIdx == 0 && !game.jokers().empty()) {
                            focusZone = FocusZone::Jokers;
                            cursorIdx = static_cast<int>(game.jokers().size()) - 1;
                        } else {
                            cursorIdx = (cursorIdx + activeCount - 1) % activeCount;
                        }
                        audio.play(Sfx::Button);
                    }
                    if (moveRight && activeCount > 0) {
                        if (focusZone == FocusZone::Jokers && cursorIdx == activeCount - 1 && !game.consumables().empty()) {
                            focusZone = FocusZone::Consumables;
                            cursorIdx = 0;
                        } else {
                            cursorIdx = (cursorIdx + 1) % activeCount;
                        }
                        audio.play(Sfx::Button);
                    }
                    if (moveUp) {
                        if (focusZone == FocusZone::Consumables && !game.jokers().empty()) {
                            focusZone = FocusZone::Jokers;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        } else if (focusZone == FocusZone::Jokers && !game.consumables().empty() && downZone == FocusZone::Shop) {
                            focusZone = FocusZone::Consumables;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        }
                    }
                    if (moveDown) {
                        if (game.phase() == GamePhase::Playing && focusZone == FocusZone::Jokers && !game.consumables().empty()) {
                            focusZone = FocusZone::Consumables;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        } else {
                            focusZone = downZone;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        }
                    }
                    if (pressed & PSP_CTRL_CROSS) {
                        lobby.traySelected = true;
                        lobby.trayMoved = false;
                        audio.play(Sfx::CardSelect);
                    }
                } else {
                    // Card is selected ("grabbed"): Left/Right moves it, mini-menu handles Use / Sell / Drop
                    if (moveLeft || (pressed & PSP_CTRL_LTRIGGER)) {
                        const bool moved = (focusZone == FocusZone::Jokers)
                                               ? game.moveJokerLeft(cursorIdx)
                                               : game.moveConsumableLeft(cursorIdx);
                        if (moved) {
                            --cursorIdx;
                            lobby.trayMoved = true;
                            audio.play(Sfx::CardSlide);
                            syncProfileAndSaveRun(true);
                        }
                    }
                    if (moveRight || (pressed & PSP_CTRL_RTRIGGER)) {
                        const bool moved = (focusZone == FocusZone::Jokers)
                                               ? game.moveJokerRight(cursorIdx)
                                               : game.moveConsumableRight(cursorIdx);
                        if (moved) {
                            ++cursorIdx;
                            lobby.trayMoved = true;
                            audio.play(Sfx::CardSlide);
                            syncProfileAndSaveRun(true);
                        }
                    }
                    if (moveDown) {
                        lobby.traySelected = false;
                        lobby.trayMoved = false;
                        focusZone = downZone;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                        return;
                    }
                    if (moveUp) {
                        lobby.traySelected = false;
                        lobby.trayMoved = false;
                        audio.play(Sfx::CardSelect);
                        return;
                    }
                    if (focusZone == FocusZone::Jokers) {
                        if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_TRIANGLE)) {
                            lobby.traySelected = false;
                            lobby.trayMoved = false;
                            audio.play(Sfx::CardSelect);
                        } else if (pressed & PSP_CTRL_CIRCLE) {
                            if (game.sellJoker(cursorIdx)) {
                                lobby.traySelected = false;
                                lobby.trayMoved = false;
                                audio.play(Sfx::Coin);
                                syncProfileAndSaveRun(true);
                            } else {
                                audio.play(Sfx::Cancel);
                            }
                        }
                    } else if (focusZone == FocusZone::Consumables) {
                        if (pressed & PSP_CTRL_TRIANGLE) {
                            lobby.traySelected = false;
                            lobby.trayMoved = false;
                            audio.play(Sfx::CardSelect);
                        } else if (pressed & PSP_CTRL_CROSS) {
                            if (lobby.trayMoved && !game.canUseConsumable(cursorIdx)) {
                                lobby.traySelected = false;
                                lobby.trayMoved = false;
                                audio.play(Sfx::CardSelect);
                            } else {
                                const ConsumableId usedId = (cursorIdx >= 0 && cursorIdx < static_cast<int>(game.consumables().size()))
                                                                ? game.consumables()[cursorIdx] : ConsumableId::Pluto;
                                lobby.traySelected = false;
                                lobby.trayMoved = false;
                                if (game.useConsumable(cursorIdx)) {
                                    if (!game.isSeeded()) lobby.profile.markConsumableDiscovered(usedId);
                                    audio.play(Sfx::Tarot);
                                    animator.startConsumableUse(usedId, game.lastMessage());
                                    syncProfileAndSaveRun(true);
                                    if (game.consumables().empty() && game.phase() == GamePhase::Playing) {
                                        focusZone = FocusZone::Hand;
                                        cursorIdx = 0;
                                    }
                                } else {
                                    audio.play(Sfx::Cancel);
                                }
                            }
                        } else if (pressed & PSP_CTRL_CIRCLE) {
                            if (game.sellConsumable(cursorIdx)) {
                                lobby.traySelected = false;
                                lobby.trayMoved = false;
                                audio.play(Sfx::Coin);
                                syncProfileAndSaveRun(true);
                            } else {
                                audio.play(Sfx::Cancel);
                            }
                        }
                    }
                }
            };

            if (animator.isScoring()) {
                if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_SQUARE)) {
                    animator.skipScoring();
                }
            } else if (animator.isDiscarding()) {
                // Let brief discard fly-off finish before next input
            } else if (game.phase() == GamePhase::BlindSelect) {
                if (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables) {
                    handleTrayFocusInput(FocusZone::Hand);
                } else {
                    if (moveUp && (!game.jokers().empty() || !game.consumables().empty())) {
                        focusZone = !game.jokers().empty() ? FocusZone::Jokers : FocusZone::Consumables;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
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
                            if (game.phase() == GamePhase::BoosterPack) {
                                animator.startPackOpen(game.activePackType());
                                focusZone = FocusZone::Shop;
                                cursorIdx = 0;
                            }
                            syncProfileAndSaveRun(true);
                        } else {
                            audio.play(Sfx::Cancel);
                        }
                    }
                }
            } else if (game.phase() == GamePhase::Playing) {
                if (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables) {
                    handleTrayFocusInput(FocusZone::Hand);
                } else if (lobby.handMoveMode) {
                    if (moveLeft || (pressed & PSP_CTRL_LTRIGGER)) {
                        if (game.moveHandCardLeft(cursorIdx)) {
                            --cursorIdx;
                            audio.play(Sfx::CardSlide);
                        }
                    }
                    if (moveRight || (pressed & PSP_CTRL_RTRIGGER)) {
                        if (game.moveHandCardRight(cursorIdx)) {
                            ++cursorIdx;
                            audio.play(Sfx::CardSlide);
                        }
                    }
                    if (moveDown || moveUp || (pressed & (PSP_CTRL_CROSS | PSP_CTRL_CIRCLE))) {
                        lobby.handMoveMode = false;
                        audio.play(Sfx::CardSelect);
                    }
                } else {
                    if (moveLeft && activeCount > 0) {
                        cursorIdx = (cursorIdx + activeCount - 1) % activeCount;
                        audio.play(Sfx::Button);
                    }
                    if (moveRight && activeCount > 0) {
                        cursorIdx = (cursorIdx + 1) % activeCount;
                        audio.play(Sfx::Button);
                    }
                    if (moveDown && activeCount > 1) {
                        lobby.handMoveMode = true;
                        audio.play(Sfx::CardSelect);
                    }
                    if (moveUp) {
                        if (!game.consumables().empty()) {
                            focusZone = FocusZone::Consumables;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        } else if (!game.jokers().empty()) {
                            focusZone = FocusZone::Jokers;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        }
                    }
                    if (pressed & PSP_CTRL_CROSS) {
                        if (game.toggleSelectCard(cursorIdx)) audio.play(Sfx::CardSelect);
                        else audio.play(Sfx::Cancel);
                    }
                    if (pressed & PSP_CTRL_SQUARE) {
                        if (game.canPlay()) {
                            audio.play(Sfx::CardSlide);
                            const int64_t scoreBefore = game.roundScore();
                            animator.setDeferredMoney(game.money());
                            const ScoreBreakdown sb = game.playSelectedHand();
                            if (!game.isSeeded()) {
                                ++lobby.profile.totalHandsPlayed;
                                if (sb.totalScore > lobby.profile.bestHandScore) {
                                    lobby.profile.bestHandScore = sb.totalScore;
                                }
                                if ((game.phase() == GamePhase::RoundWon || game.phase() == GamePhase::Victory) &&
                                    game.ante() >= 8 && game.blindType() == BlindType::Boss &&
                                    !recordedAnte8Win) {
                                    recordedAnte8Win = true;
                                    ++raSessionWins;
                                    lobby.profile.recordWin(game.deckType(), game.stake(), game.challenge());
                                }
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
                            const auto discCards = game.getSelectedCards();
                            game.discardSelectedHand();
                            animator.startDiscard(discCards);
                            syncProfileAndSaveRun(true);
                            cursorIdx = 0;
                        } else {
                            audio.play(Sfx::Cancel);
                        }
                    }
                    if (pressed & PSP_CTRL_LTRIGGER) { game.sortHand(SortMode::ByRank); audio.play(Sfx::CardSlide); }
                    if (pressed & PSP_CTRL_RTRIGGER) { game.sortHand(SortMode::BySuit); audio.play(Sfx::CardSlide); }
                }
            } else if (game.phase() == GamePhase::Victory) {
                if (!playedWinSfx) {
                    audio.play(Sfx::Win);
                    animator.spawnBurst(300.0f, 120.0f, 24, 255, 214, 72);
                    playedWinSfx = true;
                }
                if (pressed & PSP_CTRL_CROSS) {
                    audio.play(Sfx::Coin);
                    game.continueEndless();
                    syncProfileAndSaveRun(true);
                    focusZone = FocusZone::Shop;
                    cursorIdx = 0;
                }
                if (pressed & PSP_CTRL_SQUARE) {
                    audio.play(Sfx::Button);
                    const uint32_t seed = static_cast<uint32_t>(std::time(nullptr)) ^ SDL_GetTicks();
                    game.startNewRun(seed, game.deckType(), true, game.stake(), game.challenge());
                    ++lobby.profile.totalRuns;
                    recordedAnte8Win = false;
                    syncProfileAndSaveRun(true);
                    animator.reset();
                    animator.syncRoundScore(game.roundScore());
                    focusZone = FocusZone::Hand;
                    cursorIdx = 0;
                    playedWinSfx = false;
                }
                if (pressed & PSP_CTRL_CIRCLE) {
                    audio.play(Sfx::Cancel);
                    syncProfileAndSaveRun(true);
                    game.setPhase(GamePhase::MainMenu);
                    lobby.menuCursor = 0;
                }
            } else if (game.phase() == GamePhase::RoundWon) {
                if (!playedWinSfx) {
                    audio.play(Sfx::Win);
                    playedWinSfx = true;
                    lobby.cashOutStart = animator.time();
                    lobby.cashOutRevealAll = false;
                    lastCashOutRevealed = 0;
                }
                const int totalRows = cashOutRowCount(game);
                const int revealedNow = cashOutRevealedCount(lobby, animator.time(), totalRows);
                if (revealedNow > lastCashOutRevealed) {
                    lastCashOutRevealed = revealedNow;
                    audio.play(Sfx::Coin);
                }
                const bool done = cashOutFinished(lobby, animator.time(), totalRows);
                if (pressed & PSP_CTRL_CROSS) {
                    if (!done) {
                        lobby.cashOutRevealAll = true;
                        lastCashOutRevealed = totalRows;
                        audio.play(Sfx::Coin);
                    } else {
                        audio.play(Sfx::Coin);
                        lobby.cashOutStart = -1.0f;
                        lobby.cashOutRevealAll = false;
                        lastCashOutRevealed = 0;
                        game.enterShop();
                        syncProfileAndSaveRun(true);
                        focusZone = FocusZone::Shop;
                        cursorIdx = 0;
                    }
                }
            } else if (game.phase() == GamePhase::BoosterPack) {
                if (animator.isPackBursting()) {
                    if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_SQUARE)) {
                        animator.skipPackOpen();
                    }
                } else if (packTrayFocus) {
                    handleTrayFocusInput(FocusZone::Shop);
                } else if (packHandFocus) {
                    const int hCount = static_cast<int>(game.hand().size());
                    if (hCount > 0) cursorIdx = std::clamp(cursorIdx, 0, hCount - 1);
                    if (lobby.handMoveMode) {
                        if (moveLeft || (pressed & PSP_CTRL_LTRIGGER)) {
                            if (game.moveHandCardLeft(cursorIdx)) {
                                --cursorIdx;
                                audio.play(Sfx::CardSlide);
                            }
                        }
                        if (moveRight || (pressed & PSP_CTRL_RTRIGGER)) {
                            if (game.moveHandCardRight(cursorIdx)) {
                                ++cursorIdx;
                                audio.play(Sfx::CardSlide);
                            }
                        }
                        if (moveDown || moveUp || (pressed & (PSP_CTRL_CROSS | PSP_CTRL_CIRCLE))) {
                            lobby.handMoveMode = false;
                            audio.play(Sfx::CardSelect);
                        }
                    } else {
                        if (moveLeft && hCount > 0) { cursorIdx = (cursorIdx + hCount - 1) % hCount; audio.play(Sfx::Button); }
                        if (moveRight && hCount > 0) { cursorIdx = (cursorIdx + 1) % hCount; audio.play(Sfx::Button); }
                        if (moveDown && hCount > 1) {
                            lobby.handMoveMode = true;
                            audio.play(Sfx::CardSelect);
                        }
                        if (moveUp) {
                            focusZone = FocusZone::Shop;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        }
                        if (pressed & PSP_CTRL_CROSS) {
                            if (game.toggleSelectCard(cursorIdx)) audio.play(Sfx::CardSelect);
                            else audio.play(Sfx::Cancel);
                        }
                        if (pressed & PSP_CTRL_TRIANGLE) {
                            game.skipBoosterPack();
                            audio.play(Sfx::Cancel);
                            syncProfileAndSaveRun(true);
                            focusZone = (game.phase() == GamePhase::Shop) ? FocusZone::ShopExtras
                                      : (game.phase() == GamePhase::BoosterPack ? FocusZone::Shop : FocusZone::Hand);
                            cursorIdx = 0;
                        }
                    }
                } else {
                    const int pCount = static_cast<int>(game.packChoices().size());
                    if (pCount > 0) cursorIdx = std::clamp(cursorIdx, 0, pCount - 1);
                    if (moveLeft && pCount > 0) { cursorIdx = (cursorIdx + pCount - 1) % pCount; audio.play(Sfx::Button); }
                    if (moveRight && pCount > 0) { cursorIdx = (cursorIdx + 1) % pCount; audio.play(Sfx::Button); }
                    if (moveUp && (!game.jokers().empty() || !game.consumables().empty())) {
                        focusZone = !game.jokers().empty() ? FocusZone::Jokers : FocusZone::Consumables;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    }
                    if (moveDown && game.packHasHand()) {
                        focusZone = FocusZone::Hand;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    }
                    if (pressed & PSP_CTRL_CROSS) {
                        const bool validChoice = (cursorIdx >= 0 && cursorIdx < pCount);
                        const PackChoice preview = validChoice ? game.packChoices()[cursorIdx] : PackChoice{};
                        if (game.pickPackChoice(cursorIdx)) {
                            audio.play(Sfx::Tarot);
                            if (preview.kind == PackChoice::Kind::Consumable) {
                                if (!game.isSeeded()) lobby.profile.markConsumableDiscovered(preview.consumableId);
                                if (game.lastPickUsedConsumable()) {
                                    animator.startConsumableUse(preview.consumableId, game.lastMessage());
                                } else {
                                    animator.spawnBurst(300.0f, 134.0f, 12, 212, 118, 255);
                                }
                            } else {
                                animator.spawnBurst(300.0f, 134.0f, 14, 255, 214, 72);
                            }
                            syncProfileAndSaveRun(true);
                            if (game.phase() == GamePhase::Shop) {
                                focusZone = FocusZone::ShopExtras;
                                cursorIdx = 0;
                            } else if (game.phase() == GamePhase::BlindSelect) {
                                focusZone = FocusZone::Hand;
                                cursorIdx = 0;
                            }
                        } else {
                            audio.play(Sfx::Cancel);
                        }
                    }
                    if (pressed & PSP_CTRL_TRIANGLE) {
                        game.skipBoosterPack();
                        audio.play(Sfx::Cancel);
                        syncProfileAndSaveRun(true);
                        focusZone = (game.phase() == GamePhase::Shop) ? FocusZone::ShopExtras
                                  : (game.phase() == GamePhase::BoosterPack ? FocusZone::Shop : FocusZone::Hand);
                        cursorIdx = 0;
                    }
                }
            } else if (game.phase() == GamePhase::Shop) {
                if (focusZone == FocusZone::Jokers || focusZone == FocusZone::Consumables) {
                    handleTrayFocusInput(FocusZone::Shop);
                } else {
                    if (moveLeft && activeCount > 0) {
                        cursorIdx = (cursorIdx + activeCount - 1) % activeCount;
                        audio.play(Sfx::Button);
                    }
                    if (moveRight && activeCount > 0) {
                        cursorIdx = (cursorIdx + 1) % activeCount;
                        audio.play(Sfx::Button);
                    }
                    if (moveUp) {
                        if (focusZone == FocusZone::ShopExtras) {
                            focusZone = FocusZone::Shop;
                            cursorIdx = 0;
                            audio.play(Sfx::Button);
                        } else if (focusZone == FocusZone::Shop) {
                            const bool preferCons = (cursorIdx >= activeCount / 2) && !game.consumables().empty();
                            if (preferCons || game.jokers().empty()) {
                                if (!game.consumables().empty()) {
                                    focusZone = FocusZone::Consumables;
                                    cursorIdx = 0;
                                    audio.play(Sfx::Button);
                                }
                            } else {
                                focusZone = FocusZone::Jokers;
                                cursorIdx = 0;
                                audio.play(Sfx::Button);
                            }
                        }
                    }
                    if (moveDown && focusZone == FocusZone::Shop) {
                        focusZone = FocusZone::ShopExtras;
                        cursorIdx = 0;
                        audio.play(Sfx::Button);
                    }

                    if (pressed & PSP_CTRL_CROSS) {
                        if (focusZone == FocusZone::Shop) {
                            const bool validOffer = (cursorIdx >= 0 && cursorIdx < static_cast<int>(game.shopOffers().size()));
                            const ShopOffer boughtOffer = validOffer ? game.shopOffers()[cursorIdx] : ShopOffer{};
                            if (game.buyShopOffer(cursorIdx)) {
                                if (validOffer && !game.isSeeded() && boughtOffer.type == ShopOffer::Type::Consumable) {
                                    lobby.profile.markConsumableDiscovered(boughtOffer.consumableId);
                                }
                                audio.play(Sfx::Coin);
                                animator.spawnBurst(300.0f, 114.0f, 12, 255, 214, 72);
                                syncProfileAndSaveRun(true);
                            } else {
                                audio.play(Sfx::Cancel);
                            }
                        } else if (focusZone == FocusZone::ShopExtras) {
                            if (cursorIdx == 0) {
                                if (game.buyShopVoucher()) {
                                    audio.play(Sfx::Tarot);
                                    animator.spawnBurst(174.0f, 178.0f, 16, 214, 134, 255);
                                    animator.triggerShake(2.5f, 0.14f);
                                    syncProfileAndSaveRun(true);
                                } else {
                                    audio.play(Sfx::Cancel);
                                }
                            } else {
                                if (game.buyBoosterPack(cursorIdx - 1)) {
                                    audio.play(Sfx::CardSlide);
                                    animator.startPackOpen(game.activePackType());
                                    focusZone = FocusZone::Shop;
                                    cursorIdx = 0;
                                    syncProfileAndSaveRun(true);
                                } else {
                                    audio.play(Sfx::Cancel);
                                }
                            }
                        }
                    }
                    if ((pressed & PSP_CTRL_RTRIGGER) && focusZone == FocusZone::Shop) {
                        const bool validOffer = (cursorIdx >= 0 && cursorIdx < static_cast<int>(game.shopOffers().size()));
                        const ShopOffer boughtOffer = validOffer ? game.shopOffers()[cursorIdx] : ShopOffer{};
                        if (game.buyAndUseShopOffer(cursorIdx)) {
                            if (validOffer && !game.isSeeded()) {
                                lobby.profile.markConsumableDiscovered(boughtOffer.consumableId);
                            }
                            audio.play(Sfx::Tarot);
                            animator.startConsumableUse(boughtOffer.consumableId, game.lastMessage());
                            syncProfileAndSaveRun(true);
                        } else {
                            audio.play(Sfx::Cancel);
                        }
                    }
                    if (pressed & PSP_CTRL_TRIANGLE) {
                        if (game.rerollShop()) {
                            audio.play(Sfx::Coin);
                            animator.spawnBurst(300.0f, 114.0f, 14, 96, 218, 134);
                            syncProfileAndSaveRun(true);
                        } else {
                            audio.play(Sfx::Cancel);
                        }
                    }
                }
                if (pressed & PSP_CTRL_SQUARE) {
                    lobby.traySelected = false;
                    lobby.trayMoved = false;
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
                    game.startNewRun(seed, game.deckType(), true, game.stake(), game.challenge());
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

        animator.setJokerTrayLayout(static_cast<int>(game.jokers().size()), game.maxJokerSlots());
        if (!animator.isScoring()) {
            const auto notices = game.consumeJokerNotices();
            for (const auto& n : notices) {
                animator.triggerJokerNotice(n.jokerIndex, n.text, n.isMult, n.isGold, &audio);
            }
            if (inRunPhase && game.money() != prevMoney) {
                animator.notifyMoneyChange(game.money() - prevMoney);
            }
            prevMoney = game.money();
            animator.clearDeferredMoney();
        }

        animator.syncRoundScore(game.roundScore());
        if (!lobby.pause.open && !lobby.runInfo.open) {
            const bool allowHandCursor = (game.phase() == GamePhase::Playing &&
                                          focusZone == FocusZone::Hand &&
                                          !animator.isScoring());
            animator.update(dt, game.hand(), cursorIdx, allowHandCursor, &audio);
        }

        syncRAState(g_balatroRAState, game, lobby.profile, game.isSeeded(), raSessionWins, ++raFrameCounter);

        gameRenderer.render(game, animator, focusZone, cursorIdx, lobby);
        SDL_RenderPresent(sdlRenderer);
    }

    // Manual saves only (PSP Saved Data Utility) — no auto-save on exit.

    audio.shutdown();
    assets.unload();
    SDL_DestroyRenderer(sdlRenderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
    sceKernelExitGame();

    return 0;
}
