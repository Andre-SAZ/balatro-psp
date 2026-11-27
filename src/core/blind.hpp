#pragma once

#include "card.hpp"
#include <cstdint>
#include <random>

namespace balatro {

enum class BlindType : uint8_t {
    Small = 0,
    Big = 1,
    Boss = 2
};

enum class BossEffect : uint8_t {
    None = 0,
    // Standard Boss Blinds (23)
    TheHook,      // Discards 2 random cards per hand played
    TheClub,      // All Clubs cards are debuffed
    ThePsychic,   // Must play 5 cards
    TheGoad,      // All Spades cards are debuffed
    TheWindow,    // All Diamonds cards are debuffed
    TheManacle,   // -1 Hand Size
    TheWall,      // 4x Base Score
    VioletVessel, // 6x Base Score (Ante 8 Finisher; kept at index 8 for compatibility)
    TheHead,      // All Hearts cards are debuffed
    TheHouse,     // First hand is drawn face down
    TheOx,        // Playing most played hand sets money to $0
    TheArm,       // Decrease level of played poker hand
    TheFish,      // Cards drawn face down after each hand played
    TheWater,     // Start with 0 discards
    TheMouth,     // Play only 1 hand type this round
    ThePlant,     // All face cards are debuffed
    TheSerpent,   // After Play or Discard, always draw 3 cards
    ThePillar,    // Cards played previously this Ante are debuffed
    TheNeedle,    // Play only 1 hand (1x base score)
    TheTooth,     // Lose $1 per card played
    TheFlint,     // Base Chips and Mult are halved
    TheMark,      // All face cards are drawn face down
    TheEye,       // No repeat hand types this round
    TheWheel,     // 1 in 7 cards get drawn face down
    // Remaining Ante 8 Finisher Blinds (4)
    AmberAcorn,   // Flips and shuffles all Joker cards
    VerdantLeaf,  // All cards debuffed until 1 Joker sold
    CrimsonHeart, // One random Joker disabled every hand
    CeruleanBell, // Forces 1 card to always be selected
    Count
};

struct BlindInfo {
    int ante = 1;
    BlindType type = BlindType::Small;
    BossEffect bossEffect = BossEffect::None;
    const char* name = "Small Blind";
    const char* description = "";
    int64_t targetScore = 300;
    int rewardMoney = 3;
    int chipIconIndex = 0; // Index in blind_chips.png (8x4 grid)
};

int64_t getAnteBaseChips(int ante, int stakeLevel = 0);
bool isFinisherBoss(BossEffect effect);
int bossMinAnte(BossEffect effect);
BossEffect rollRandomBoss(int ante, uint32_t usedBossMask, std::mt19937& rng);
BlindInfo createBlindInfo(int ante, BlindType type, int stakeLevel = 0);
BlindInfo createBlindInfo(int ante, BlindType type, BossEffect forcedBoss, int stakeLevel = 0);
bool isCardDebuffedByBlind(const Card& card,
                           const BlindInfo& blind,
                           bool pareidolia = false,
                           bool smeared = false);

} // namespace balatro
