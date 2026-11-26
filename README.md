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

## Roadmap / To-Do

### Jokers & Scoring Mechanics
- [ ] **Per-Joker runtime state & scaling**: Track persistent counters/bonuses on `JokerInstance` for scaling and decaying Jokers (*Green Joker*, *Ride the Bus*, *Runner*, *Square Joker*, *Spare Trousers*, *Constellation*, *Hologram*, *Vampire*, *Madness*, *Campfire*, *Obelisk*, *Wee Joker*, *Canio*, *Yorick*, *Ice Cream*, *Popcorn*, *Ramen*, *Gros Michel* / *Cavendish* extinction chance, etc.).
- [ ] **Unique logic for remaining Jokers**: Replace the parameter/rarity fallback in `src/core/joker.cpp` with authentic mechanics for the remaining utility, economy, and rule-bending Jokers (*Four Fingers*, *Shortcut*, *Smeared Joker*, *Splash*, *Pareidolia*, *DNA*, *Trading Card*, *Showman*, *Perkeo*, *Invisible Joker*, etc.).
- [ ] **Held-in-hand & Retrigger triggers**: Move held-in-hand effects (*Baron*, *Shoot the Moon*, *Raised Fist*) out of scored-card hooks and add retrigger support (*Hanging Chad*, *Sock and Buskin*, *Hack*, *Dusk*, *Seltzer*, *Mime*).
- [ ] **Joker Editions**: Support *Foil*, *Holographic*, *Polychrome*, and *Negative* (+1 Joker slot) editions in the Shop and scoring pipeline.

### Consumables, Shop & Card Modifiers
- [ ] **Remaining Tarot & Planet cards**: Add the remaining 15 Tarot cards (*The Fool*, *The Magician*, *Death*, *The Hanged Man*, *Strength*, *Wheel of Fortune*, *The Chariot*, *The Devil*, *The Star*, *The Moon*, *The Sun*, *The World*, etc.) and the 3 secret Planet cards (*Planet X*, *Ceres*, *Eris*).
- [ ] **Spectral cards**: Implement the 18 Spectral cards and their deck/joker manipulation effects.
- [ ] **Vouchers & Booster Packs**: Add the Shop Voucher slot (persistent run upgrades) and openable Booster Packs (*Arcana*, *Celestial*, *Standard*, *Buffoon*, *Spectral*).
- [ ] **Full Card Enhancements, Editions & Seals**: Implement *Steel* (held-in-hand X1.5 Mult), *Gold* (held-in-hand +$3), *Lucky* (random +20 Mult / +$20), *Glass* 1-in-4 shatter chance, visual/acquisition support for card Editions, and *Red* / *Blue* / *Gold* / *Purple* Seals.

### Blinds, Decks & Progression
- [ ] **Remaining Boss Blinds & randomization**: Implement the remaining 20 Boss Blinds and Ante 8 Finisher Blinds, with randomized non-repeating Boss selection per run.
- [ ] **Skip Tags**: Replace the flat `+$5` Blind skip reward with authentic Skip Tags (*Investment*, *Double*, *Rare/Uncommon*, *Foil/Holo/Poly/Negative*, *Voucher*, *Boss*, etc.).
- [ ] **Remaining Decks**: Add the other 11 playable Decks (*Black*, *Magic*, *Nebula*, *Ghost*, *Abandoned*, *Checkered*, *Zodiac*, *Painted*, *Anaglyph*, *Plasma*, *Erratic*).
- [ ] **Stakes & Challenges**: Add the 8 Stake difficulty tiers (White through Gold Stake, including *Eternal*, *Perishable*, and *Rental* stickers) and Challenge runs.

### UI, Quality of Life & PSP Polish
- [ ] **Run Info & Deck Viewer**: Add an in-run overlay to inspect Poker Hand levels/play counts, remaining cards in the draw pile/full deck, and active Vouchers/Blinds.
- [ ] **Ante 8 Victory & Endless Mode screen**: Add a dedicated Victory modal after defeating the Ante 8 Boss with options to continue into Endless Mode or start a New Run.
- [ ] **Pause & Options menu**: Turn `START` into a proper Pause/Options menu (animation speed, separate Music/SFX volume, seeded runs, Return to Menu).
- [ ] **PSP XMB & Hardware integration**: Add `ICON0.PNG` / `PIC1.PNG` packaging for the PSP XMB, register the PSP Home-button exit callback, and continue VRAM/FPS optimization on real hardware.

