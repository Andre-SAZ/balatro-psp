# Balatro PSP

Native **C++17 + SDL2** reimplementation of **Balatro** for the **Sony PSP** (`480×272`), targeting both real PSP hardware and PPSSPP.

## Download & Installation
Grab the latest ready-to-play release from **[GitHub Releases](https://github.com/Andre-SAZ/balatro-psp/releases/latest)**:
1. Download `Balatro-PSP-v1.1.zip`.
2. Extract the `BALATRO_PSP/` folder directly into `ms0:/PSP/GAME/` on your PSP Memory Stick (or open `BALATRO_PSP/EBOOT.PBP` in **PPSSPP**).
3. Launch **Balatro PSP** from the XMB and play!

> **RetroAchievements developers**: `v1.1+` permanently pins the 208-byte static RAM mirror (`g_balatroRAState` v2) at **`0x08F00000` (RA `0x00F00000`, signature `"BLRA"`)** via `tools/psp_balatro.ld` so its address never changes across future builds. Includes owned Jokers (`ownedJokerIds[20]`), last played hand (`playedCard*[5]`), held consumables, and the permanent `unlockAllFlag` guard. See [`docs/retroachievements_ram.md`](docs/retroachievements_ram.md) for the complete byte-by-byte map and all 150 Joker IDs.

## Features
- **Full Poker Engine (`src/core/`)**: All 13 poker hands (`High Card` through `Flush Five`, including Ace-low straights and Royal Flush), authentic Chips × Mult calculation, hand leveling, and Ante 1–8+ Blind scaling.
- **All 150 Jokers**: Complete catalog with unique authentic logic for every Joker (no generic fallback), left-to-right scoring hooks (including `Blueprint` and `Brainstorm`), per-Joker runtime state & scaling, held-in-hand & retrigger hooks, Joker Editions (`Foil`, `Holographic`, `Polychrome`, `Negative`), Stake stickers (*Eternal*, *Perishable*, *Rental*), and in-tray reordering (`L`/`R`).
- **Consumables, Vouchers & Booster Packs**: All 12 Planet cards (9 standard + 3 secret), all 22 Tarot cards, all 18 Spectral cards, 24 persistent Tier 1 & Tier 2 Vouchers, and 15 openable Booster Packs (*Arcana*, *Celestial*, *Standard*, *Buffoon*, *Spectral*) with authentic weighted Shop/Pack rarity probabilities (`70% Common / 25% Uncommon / 5% Rare`, Legendary exclusive to *The Soul*).
- **All 15 Decks, 8 Stakes & 20 Challenges**: Playable Decks (`Red` through `Erratic`), cumulative Stakes (`White` through `Gold` with real `chips.png` & `stickers.png`), and all 20 authentic Challenges (*The Omelette* through *Jokerless*).
- **All 28 Boss Blinds & 20 Skip Tags**: All 23 standard Boss Blinds and 5 Ante 8 Finisher Blinds with non-repeating randomized selection per run, plus 20 authentic Skip Tags with `tags.png` icons in Blind Select.
- **PSP Polish & Animations**: Pixel-art PlayStation button icons across every screen (`buttons.png`), word-wrapped readable descriptions, animated Booster Pack burst & card fan-out, Tarot/Planet/Spectral use animations, discard fly-off, staggered post-scoring card dealing, particle bursts, micro screen-shake, floating money popups, `ICON0.PNG`/`PIC1.PNG` XMB cover art, PSP Home-button auto-save callback, and 333 MHz CPU clock.
- **Audio & Dual Save System**: Streaming OGG music + SFX (`SDL2_mixer`) with independent Music/SFX volume controls and `SELECT` mute toggle, plus atomic persistent roguelite profile (`save/profile.sav`) and auto-saved mid-run state (`save/run.sav`).

## Controls (PSP)
- **D-Pad / Analog**: Navigate cards, menus, Shop rows, and trays (`▲`/`▼` switches between Hand / Shop / Items / Jokers)
- **Cross (`×`)**: Select card / Confirm / Buy / Pick pack card / Use consumable
- **Circle (`○`)**: Open **Run Info & Deck Viewer** (in-run) / Back / Close modal
- **Square (`□`)**: Play selected hand / Next Blind (in Shop) / Next page (in Collection)
- **Triangle (`△`)**: Discard selected cards / Reroll Shop / Sell Joker or Item / Skip Blind or Booster Pack
- **L / R**: Sort hand by Rank / Suit, reorder Jokers in tray, or switch tabs in Run Info / Deck Select / Collection
- **Select**: Mute / Unmute audio
- **Start**: Open **Pause & Options** menu (Game Speed `1x`/`2x`/`4x`, Music/SFX volume, New Run, Save & Main Menu)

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
- [x] **Per-Joker runtime state & scaling**: Track persistent counters/bonuses on `JokerInstance` for scaling and decaying Jokers (*Green Joker*, *Ride the Bus*, *Runner*, *Square Joker*, *Spare Trousers*, *Constellation*, *Hologram*, *Vampire*, *Madness*, *Campfire*, *Obelisk*, *Wee Joker*, *Canio*, *Yorick*, *Ice Cream*, *Popcorn*, *Ramen*, *Gros Michel* / *Cavendish* extinction chance, etc.).
- [x] **Held-in-hand & Retrigger triggers**: Dedicated held-in-hand hooks (*Baron*, *Shoot the Moon*, *Raised Fist*) and retrigger support (*Hanging Chad*, *Sock and Buskin*, *Hack*, *Dusk*, *Seltzer*, *Mime*).
- [x] **Joker Editions (Core)**: Support *Foil*, *Holographic*, *Polychrome*, and *Negative* (+1 Joker slot) editions in the Shop and scoring pipeline.
- [x] **Unique logic for all 150 Jokers**: Replaced the remaining fallback in `src/core/joker.cpp` with authentic mechanics for all 150 Jokers (including *Sixth Sense*, *Séance*, *Hallucination*, *Diet Cola*, and *The Idol*).

### Consumables, Shop & Card Modifiers
- [x] **Remaining Tarot & Planet cards**: All 22 Tarot cards and all 12 Planet cards (including *Planet X*, *Ceres*, *Eris*).
- [x] **Spectral cards**: All 18 Spectral cards (*Familiar* through *Cryptid*, plus *The Soul* & *Black Hole*), Spectral Booster Packs, *Omen Globe* Arcana integration, and *Ghost Deck* starting *Hex*.
- [x] **Vouchers & Booster Packs**: Shop Voucher slot (24 persistent Tier 1 & Tier 2 Vouchers) and openable Booster Packs (*Arcana*, *Celestial*, *Standard*, *Buffoon*, and *Spectral* in Normal/Jumbo/Mega tiers, with Pack Skip triggering *Red Card*).
- [x] **Card Enhancements, Editions & Seals (Acquisition & UI)**: Full core effects, acquisition via Standard Packs & Spectral cards (*Talisman*, *Deja Vu*, *Trance*, *Medium*, *Aura*), and PSP UI rendering.

### Blinds, Decks & Progression
- [x] **All 28 Boss Blinds & randomization**: All 23 standard Boss Blinds and 5 Ante 8 Finisher Blinds with non-repeating randomized selection per run.
- [x] **All 15 playable Decks**: *Red*, *Blue*, *Yellow*, *Green*, *Black*, *Magic*, *Nebula*, *Ghost*, *Abandoned*, *Checkered*, *Zodiac*, *Painted*, *Anaglyph*, *Plasma*, and *Erratic*.
- [x] **Skip Tags**: Replaced the flat `+$5` skip reward with 20 authentic Skip Tags (*Uncommon*, *Rare*, *Negative*, *Foil*, *Holo*, *Polychrome*, *Coupon*, *Double*, *Investment*, *Top-Up*, *Juggle*, *Boss*, *Charm*, *Meteor*, *Standard*, *Buffoon*, *Orbital*, *Speed*, *Economy*, *D6*) using `tags.png` icons in Blind Select and full Anaglyph Deck *Double Tag* support.
- [x] **Stakes, Challenges & Roguelite Unlocks**: All 8 Stake difficulty tiers (White through Gold Stake, unlocked per-Deck by winning Ante 8 on the previous Stake, with beaten Stake stickers on Decks and *Eternal*/*Perishable*/*Rental* Joker stickers), authentic Deck & Challenge unlock conditions (padlock card back + unlock requirements in Deck Select, plus a `SELECT` *Unlock All* profile toggle), and 10 playable Challenges.

### UI, Quality of Life & PSP Polish
- [x] **Card, Joker & Boss UI parity**: Render `Steel`/`Gold`/`Lucky` enhancements, card & Joker Editions (`Foil`/`Holo`/`Polychrome`/`Negative`), card Seals (`Red`/`Blue`/`Gold`/`Purple`), face-down cards/Jokers (*The House*, *The Fish*, *The Mark*, *The Wheel*, *Amber Acorn*), disabled Joker (*Crimson Heart*), and forced selection (*Cerulean Bell*).
- [x] **Run Info & Deck Viewer**: In-run `[O]` overlay with 3 tabs (`Poker Hands` levels/play counts, `Deck Viewer` 4×13 suit×rank matrix for Draw Pile vs Full Deck + modifier counts, and `Blinds & Run` summary).
- [x] **Ante 8 Victory & Endless Mode screen**: Dedicated `YOU WIN!` Victory modal after defeating the Ante 8 Boss with options to continue into **Endless Mode** (`Ante 9+`), start a New Run, or return to the Main Menu.
- [x] **Pause & Options menu**: In-run `START` Pause/Options overlay (Game Speed `1x`/`2x`/`4x`, separate Music & SFX volume, New Run, Save & Main Menu, and current Run Seed display).
- [x] **Seeded runs**: Authentic 8-character alphanumeric Run Seeds (`0-9`, `A-Z`) with a custom seed editor in Deck Select (`△`) and full seed display in Pause, Victory, and Game Over screens.
- [x] **PSP XMB & Hardware integration**: Custom cover art `ICON0.PNG` (`144×80`) and `PIC1.PNG` (`480×272`) packaged into `EBOOT.PBP`, PSP Home-button exit callback with auto-save on exit, and 333 MHz CPU clock.
- [x] **Animations, Juice & PlayStation Button Icons**: Pixel-art PlayStation button prompts across all menus (`buttons.png`), word-wrapped 12pt descriptions, Booster Pack burst & card fan-out, Tarot/Planet/Spectral use animations, discard fly-off, staggered post-scoring card dealing, particle bursts, micro screen-shake, and floating money popups.
- [x] **Authentic Shop & Pack Probabilities**: Weighted Joker rarity odds (`70% Common / 25% Uncommon / 5% Rare`, Legendary exclusive to *The Soul*), weighted Booster Pack families & sizes, and Ghost Deck / Omen Globe Spectral rates.

