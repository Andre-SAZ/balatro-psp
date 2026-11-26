# Balatro PSP

Native **C++17 + SDL2** reimplementation of **Balatro** for the **Sony PSP** (`480×272`), targeting both real PSP hardware and PPSSPP.

## Features
- **Full Poker Engine (`src/core/`)**: All 13 poker hands (`High Card` through `Flush Five`, including Ace-low straights and Royal Flush), authentic Chips × Mult calculation, hand leveling, and Ante 1–8+ Blind scaling.
- **All 150 Jokers**: Complete catalog with left-to-right scoring hooks (including `Blueprint` and `Brainstorm`), passive modifiers (`Juggler`, `Troubadour`, `Drunkard`, `Burglar`, `Stuntman`, `Chicot`, etc.), and in-tray reordering (`L`/`R`).
- **Consumables & Shop**: 9 Planet cards, 7 Tarot cards (with persistent deck enhancements), animated Shop between Blinds, rerolls, and selling.
- **Authentic Lobby & Flow**: Animated title screen, 4 playable Decks (Red, Blue, Yellow, Green), paginated Collection viewer (150 Jokers + 16 Planets/Tarots), and Blind Select with Skip bonus.
- **Boss Blinds**: Active effects for *The Hook*, *The Club*, *The Psychic*, *The Goad*, *The Window*, *The Manacle*, *The Wall*, and *Violet Vessel*.
- **Audio (`SDL2_mixer`)**: Streaming OGG music + SFX with `SELECT` mute toggle.
- **Dual Save System**: Atomic persistent roguelite profile (`save/profile.sav`) + auto-saved mid-run state (`save/run.sav`) with `CONTINUE` in the Lobby and permadeath on Game Over.

## Controls (PSP)
- **D-Pad / Analog**: Navigate cards, menus, and trays (`▲`/`▼` switches between Hand / Items / Jokers)
- **X**: Select card / Confirm / Buy / Use consumable
- **Square (`□`)**: Play selected hand / Next Blind (in Shop) / Next page (in Collection)
- **Triangle (`△`)**: Discard selected cards / Reroll Shop / Sell Joker or Item / Skip Blind
- **L / R**: Sort hand by Rank / Suit — or reorder Jokers when focused on the Jokers tray
- **Select**: Mute / Unmute audio
- **Start**: Pause / Return to Main Menu (auto-saves run)

## Building

### Prerequisites
- [PSPSDK (`pspdev`)](https://pspdev.github.io/) with `SDL2`, `SDL2_image`, `SDL2_ttf`, and `SDL2_mixer`
- `PSPDEV` environment variable and `$PSPDEV/bin` in `PATH`
- Node.js (to run the asset resizing pipeline on your own copy of Balatro)

### 1. Prepare Assets (from your own copy of Balatro)
Copyrighted assets are **not** included in this repository. Extract the `1x/` textures, `m6x11plus.ttf`, and `.ogg` sounds from your own copy of Balatro into `assets_raw/` and run:
```bash
node tools/prepare_assets.mjs
```
All spritesheets are resized cleanly to `<= 512×512` to respect the PSP GPU hardware limit and 2 MB VRAM budget.

### 2. Compile `EBOOT.PBP`
```bash
psp-cmake -B build
cmake --build build
```

### 3. Run Unit Tests (Host)
```bash
g++ -std=c++17 -O2 -Wall -Wextra \
  src/core/joker.cpp src/core/consumable.cpp src/core/poker_hand.cpp \
  src/core/blind.cpp src/core/game_state.cpp src/core/save_manager.cpp \
  tests/test_core.cpp -o /tmp/test_balatro_core && /tmp/test_balatro_core
```

### 4. Deploy to PSP
Copy `build/EBOOT.PBP` and `build/assets/` to `ms0:/PSP/GAME/BalatroPSP/` on your Memory Stick.
