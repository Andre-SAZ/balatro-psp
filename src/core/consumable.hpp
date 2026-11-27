#pragma once

#include "card.hpp"
#include "poker_hand.hpp"

#include <cstdint>

namespace balatro {

enum class ConsumableKind : uint8_t {
    Planet = 0,
    Tarot = 1,
    Spectral = 2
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

    // Spectrals (all 18)
    Familiar,       // Destroy 1 random card in hand, add 3 random Enhanced face cards
    Grim,           // Destroy 1 random card in hand, add 2 random Enhanced Aces
    Incantation,    // Destroy 1 random card in hand, add 4 random Enhanced numbered cards
    Talisman,       // Add Gold Seal to 1 selected card
    Aura,           // Add Foil, Holo, or Polychrome to 1 selected card
    Wraith,         // Create a random Rare Joker, set money to $0
    Sigil,          // Convert all cards in hand to a single random Suit
    Ouija,          // Convert all cards in hand to a single random Rank, -1 hand size
    Ectoplasm,      // Add Negative to a random Joker, -1 hand size
    Immolate,       // Destroy 5 random cards in hand, gain $20
    Ankh,           // Create a copy of a random Joker, destroy all other Jokers
    DejaVu,         // Add Red Seal to 1 selected card
    Hex,            // Add Polychrome to a random Joker, destroy all other Jokers
    Trance,         // Add Blue Seal to 1 selected card
    Medium,         // Add Purple Seal to 1 selected card
    Cryptid,        // Create 2 copies of 1 selected card in hand
    TheSoul,        // Create a Legendary Joker
    BlackHole,      // Upgrade every poker hand by 1 level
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
int spectralStartIndex();
int spectralCount();

enum class VoucherId : uint8_t {
    Overstock = 0,     // +1 shop offer slot
    OverstockPlus,     // +1 additional shop offer slot
    ClearanceSale,     // 25% off shop prices
    Liquidation,       // 50% off shop prices
    Hone,              // 2x Foil/Holo/Poly rate
    GlowUp,            // 4x Foil/Holo/Poly rate
    RerollSurplus,     // Rerolls cost $2 less
    RerollGlut,        // Rerolls cost $4 less total
    CrystalBall,       // +1 consumable slot
    OmenGlobe,         // +1 choice in Arcana Packs
    Grabber,           // +1 hand per round
    NachoTong,         // +1 additional hand per round
    Wasteful,          // +1 discard per round
    Recyclomancy,      // +1 additional discard per round
    SeedMoney,         // Interest cap $10
    MoneyTree,         // Interest cap $20
    PaintBrush,        // +1 hand size
    Palette,           // +1 additional hand size
    Telescope,         // Celestial Packs guarantee most-played hand Planet
    Observatory,       // Planets used give +1 extra level for most-played hand
    Hieroglyph,        // -1 Ante, -1 hand per round
    Petroglyph,        // -1 Ante, -1 discard per round
    Blank,             // Does nothing? Unlocks Antimatter
    Antimatter,        // +1 Joker slot
    Count
};

struct VoucherDef {
    VoucherId id;
    const char* name;
    const char* description;
    int cost;
    int spriteCol; // In vouchers.png (9x4 grid)
    int spriteRow;
    bool hasPrerequisite;
    VoucherId prerequisite;
};

const VoucherDef& getVoucherDef(VoucherId id);

enum class BoosterPackType : uint8_t {
    Arcana = 0,
    JumboArcana,
    MegaArcana,
    Celestial,
    JumboCelestial,
    MegaCelestial,
    Standard,
    JumboStandard,
    MegaStandard,
    Buffoon,
    JumboBuffoon,
    MegaBuffoon,
    Spectral,
    JumboSpectral,
    MegaSpectral,
    Count
};

enum class BoosterPackFamily : uint8_t {
    Arcana = 0,
    Celestial,
    Standard,
    Buffoon,
    Spectral
};

struct BoosterPackDef {
    BoosterPackType type;
    BoosterPackFamily family;
    const char* name;
    const char* description;
    int cost;
    int cardCount;
    int pickCount;
    int spriteCol; // In boosters.png (4x9 grid)
    int spriteRow;
};

const BoosterPackDef& getBoosterPackDef(BoosterPackType type);

enum class SkipTagId : uint8_t {
    Uncommon = 0,   // Shop has a free Uncommon Joker
    Rare,           // Shop has a free Rare Joker
    Negative,       // Next shop Joker is Negative & free
    Foil,           // Next shop Joker is Foil & free
    Holographic,    // Next shop Joker is Holographic & free
    Polychrome,     // Next shop Joker is Polychrome & free
    Coupon,         // Initial cards & packs in next shop are $0
    Double,         // Copies your next selected Tag
    Investment,     // Gain $25 after defeating Boss Blind
    TopUp,          // Create up to 2 Common Jokers (if room)
    Juggle,         // +3 hand size next round
    Boss,           // Rerolls this Ante's Boss Blind
    Charm,          // Gives a free Mega Arcana Pack
    Meteor,         // Gives a free Mega Celestial Pack
    Standard,       // Gives a free Mega Standard Pack
    Buffoon,        // Gives a free Mega Buffoon Pack
    Orbital,        // Upgrades a random Poker Hand by +3 levels
    Speed,          // Gives $5 per skipped Blind this run
    Economy,        // Doubles your money (max +$40)
    D6,             // Rerolls in next shop start at $0
    Count
};

struct SkipTagDef {
    SkipTagId id;
    const char* name;
    const char* shortDesc;
    int spriteCol; // In tags.png (6x5 grid, 24x24)
    int spriteRow;
};

const SkipTagDef& getSkipTagDef(SkipTagId id);

} // namespace balatro
