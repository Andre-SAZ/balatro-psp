#pragma once

#include "card.hpp"
#include <cstdint>

namespace balatro {

enum class BlindType : uint8_t {
    Small = 0,
    Big = 1,
    Boss = 2
};

enum class BossEffect : uint8_t {
    None = 0,
    TheHook,      // Discards 2 random cards per hand played
    TheClub,      // All Clubs cards are debuffed
    ThePsychic,   // Must play 5 cards
    TheGoad,      // All Spades cards are debuffed
    TheWindow,    // All Diamonds cards are debuffed
    TheManacle,   // -1 Hand Size
    TheWall,      // 4x Base Score
    VioletVessel  // 6x Base Score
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

int64_t getAnteBaseChips(int ante);
BlindInfo createBlindInfo(int ante, BlindType type);
bool isCardDebuffedByBlind(const Card& card, const BlindInfo& blind);

} // namespace balatro
