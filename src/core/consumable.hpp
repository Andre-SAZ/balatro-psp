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
    // Planets (9 standard + 3 secret)
    Pluto = 0,
    Mercury,
    Uranus,
    Venus,
    Saturn,
    Jupiter,
    Earth,
    Mars,
    Neptune,
    PlanetX,        // Five of a Kind (secret)
    Ceres,          // Flush House (secret)
    Eris,           // Flush Five (secret)

    // Tarots (all 22 Major Arcana)
    TheEmpress,     // Up to 2 selected cards -> Mult (+4 Mult)
    TheHierophant,  // Up to 2 selected cards -> Bonus (+30 Chips)
    TheLovers,      // 1 selected card -> Wild
    Justice,        // 1 selected card -> Glass (X2 Mult)
    TheTower,       // 1 selected card -> Stone (+50 Chips)
    TheHermit,      // Double money (max +$20)
    Temperance,     // Sum of owned Joker sell values (max +$50)
    TheFool,        // Create last Tarot or Planet card used this run
    TheMagician,    // Up to 2 selected cards -> Lucky
    TheHighPriestess, // Create up to 2 random Planet cards
    TheEmperor,     // Create up to 2 random Tarot cards
    TheChariot,     // 1 selected card -> Steel
    WheelOfFortune, // 1 in 4 chance to add Foil/Holo/Poly to a random Joker
    Strength,       // Increase rank of up to 2 selected cards by 1
    TheHangedMan,   // Destroy up to 2 selected cards
    Death,          // Select 2 cards, convert left card into right card
    TheDevil,       // 1 selected card -> Gold
    TheStar,        // Convert up to 3 selected cards to Diamonds
    TheMoon,        // Convert up to 3 selected cards to Clubs
    TheSun,         // Convert up to 3 selected cards to Hearts
    Judgement,      // Create a random Joker card
    TheWorld,       // Convert up to 3 selected cards to Spades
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
ConsumableId planetForHandType(HandType type);
bool isSecretPlanet(ConsumableId id);
int planetStartIndex();
int planetCount();
int tarotStartIndex();
int tarotCount();

} // namespace balatro
