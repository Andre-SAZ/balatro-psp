#pragma once

#include "card.hpp"
#include "poker_hand.hpp"

#include <cstdint>

namespace balatro {

enum class ConsumableKind : uint8_t {
    Planet = 0,
    Tarot = 1
};

enum class ConsumableId : uint8_t {
    // Planets (upgrade poker hands)
    Pluto = 0,
    Mercury,
    Uranus,
    Venus,
    Saturn,
    Jupiter,
    Earth,
    Mars,
    Neptune,
    // Tarots (enhance selected cards or grant money)
    TheEmpress,     // Up to 2 selected cards -> Mult (+4 Mult)
    TheHierophant,  // Up to 2 selected cards -> Bonus (+30 Chips)
    TheLovers,      // 1 selected card -> Wild
    Justice,        // 1 selected card -> Glass (X2 Mult)
    TheTower,       // 1 selected card -> Stone (+50 Chips)
    TheHermit,      // Double money (max +$20)
    Temperance,     // Sum of owned Joker sell values (max +$50)
    Count
};

struct ConsumableDef {
    ConsumableId id;
    ConsumableKind kind;
    const char* name;
    const char* description;
    int cost;
    int spriteCol; // In tarots.png (10x6 grid)
    int spriteRow;
    HandType targetHand;
    Enhancement targetEnhancement;
    int maxSelect; // 0 = no card selection required
};

const ConsumableDef& getConsumableDef(ConsumableId id);
int planetStartIndex();
int planetCount();
int tarotStartIndex();
int tarotCount();

} // namespace balatro
