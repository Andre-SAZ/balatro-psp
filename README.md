# Balatro PSP

Native **C++17 + SDL2** reimplementation of **Balatro** for the **Sony PSP** (`480×272`), targeting both real PSP hardware and PPSSPP.

## Features
- **Full Poker Engine (`src/core/`)**: All 13 poker hands (`High Card` through `Flush Five`, including Ace-low straights and Royal Flush), authentic Chips × Mult calculation, hand leveling, and Ante 1–8+ Blind scaling.
- **All 150 Jokers**: Complete catalog with left-to-right scoring hooks (including `Blueprint` and `Brainstorm`), per-Joker runtime state & scaling, held-in-hand & retrigger hooks, Joker Editions (`Foil`, `Holographic`, `Polychrome`, `Negative`), passive/rule-bending modifiers (`Four Fingers`, `Shortcut`, `Smeared Joker`, `Splash`, `Pareidolia`, `Perkeo`, `Chicot`, etc.), and in-tray reordering (`L`/`R`).
- **Consumables & Shop**: All 12 Planet cards (9 standard + 3 secret), all 22 Tarot cards, all 18 Spectral cards, 24 persistent Vouchers, and 15 openable Booster Packs (*Arcana*, *Celestial*, *Standard*, *Buffoon*, *Spectral*) in the animated Shop.
- **Authentic Lobby & Flow**: Animated title screen, all 15 playable Decks (`Red` through `Erratic`), paginated Collection viewer (150 Jokers + 52 Consumables), Blind Select with 20 authentic Skip Tags, Pause/Options menu (`START`), and Run Info & Deck Viewer (`O`).
- **All 28 Boss Blinds**: All 23 standard Boss Blinds and 5 Ante 8 Finisher Blinds (*Violet Vessel*, *Amber Acorn*, *Verdant Leaf*, *Crimson Heart*, *Cerulean Bell*) with non-repeating randomized selection per run.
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
- [x] **Stakes & Challenges**: All 8 Stake difficulty tiers (White through Gold Stake, with *Eternal*, *Perishable*, and *Rental* Joker stickers rendered from `stickers.png` and Stake chips from `chips.png`) plus 10 playable Challenges (*The Omelette*, *15 Minute City*, *Rich get Richer*, *On a Knife's Edge*, *X-Ray Vision*, *Mad World*, *Luxury Tax*, *Non-Perishable*, *Fragile*, *Jokerless*).

### UI, Quality of Life & PSP Polish
- [x] **Card, Joker & Boss UI parity**: Render `Steel`/`Gold`/`Lucky` enhancements, card & Joker Editions (`Foil`/`Holo`/`Polychrome`/`Negative`), card Seals (`Red`/`Blue`/`Gold`/`Purple`), face-down cards/Jokers (*The House*, *The Fish*, *The Mark*, *The Wheel*, *Amber Acorn*), disabled Joker (*Crimson Heart*), and forced selection (*Cerulean Bell*).
- [x] **Run Info & Deck Viewer**: In-run `[O]` overlay with 3 tabs (`Poker Hands` levels/play counts, `Deck Viewer` 4×13 suit×rank matrix for Draw Pile vs Full Deck + modifier counts, and `Blinds & Run` summary).
- [ ] **Ante 8 Victory & Endless Mode screen**: Add a dedicated Victory modal after defeating the Ante 8 Boss with options to continue into Endless Mode or start a New Run.
- [x] **Pause & Options menu**: In-run `START` Pause/Options overlay (Game Speed `1x`/`2x`/`4x`, separate Music & SFX volume, New Run, Save & Main Menu).
- [ ] **Seeded runs**: Allow viewing and entering custom run seeds in Deck Select / Pause.
- [x] **PSP XMB & Hardware integration**: Generated `ICON0.PNG` (`144×80`) and `PIC1.PNG` (`480×272`) packaged into `EBOOT.PBP`, registered the PSP Home-button exit callback with auto-save on exit, and enabled 333 MHz CPU clock.

