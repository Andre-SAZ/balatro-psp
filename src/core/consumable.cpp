#include "consumable.hpp"

#include <array>

namespace balatro {

namespace {

constexpr std::array<ConsumableDef, static_cast<size_t>(ConsumableId::Count)> kConsumableDefs = {{
    // Planets (exact positions in tarots.png rows 2..3)
    {ConsumableId::Pluto,            ConsumableKind::Planet, "Pluto",              "Lvl up High Card (+10/+1)",          3, 8, 3, HandType::HighCard,      Enhancement::None,  0},
    {ConsumableId::Mercury,          ConsumableKind::Planet, "Mercury",            "Lvl up Pair (+15/+1)",               3, 0, 3, HandType::Pair,          Enhancement::None,  0},
    {ConsumableId::Uranus,           ConsumableKind::Planet, "Uranus",             "Lvl up Two Pair (+20/+1)",           3, 6, 3, HandType::TwoPair,       Enhancement::None,  0},
    {ConsumableId::Venus,            ConsumableKind::Planet, "Venus",              "Lvl up 3 of a Kind (+20/+2)",        3, 1, 3, HandType::ThreeOfAKind,  Enhancement::None,  0},
    {ConsumableId::Saturn,           ConsumableKind::Planet, "Saturn",             "Lvl up Straight (+30/+3)",           3, 5, 3, HandType::Straight,      Enhancement::None,  0},
    {ConsumableId::Jupiter,          ConsumableKind::Planet, "Jupiter",            "Lvl up Flush (+15/+2)",              3, 4, 3, HandType::Flush,         Enhancement::None,  0},
    {ConsumableId::Earth,            ConsumableKind::Planet, "Earth",              "Lvl up Full House (+25/+2)",         3, 2, 3, HandType::FullHouse,     Enhancement::None,  0},
    {ConsumableId::Mars,             ConsumableKind::Planet, "Mars",               "Lvl up 4 of a Kind (+30/+3)",        3, 3, 3, HandType::FourOfAKind,   Enhancement::None,  0},
    {ConsumableId::Neptune,          ConsumableKind::Planet, "Neptune",            "Lvl up Str. Flush (+40/+4)",         3, 7, 3, HandType::StraightFlush, Enhancement::None,  0},
    {ConsumableId::PlanetX,          ConsumableKind::Planet, "Planet X",           "Lvl up Five of a Kind (+35/+3)",     3, 9, 2, HandType::FiveOfAKind,   Enhancement::None,  0},
    {ConsumableId::Ceres,            ConsumableKind::Planet, "Ceres",              "Lvl up Flush House (+40/+4)",        3, 8, 2, HandType::FlushHouse,    Enhancement::None,  0},
    {ConsumableId::Eris,             ConsumableKind::Planet, "Eris",               "Lvl up Flush Five (+50/+3)",         3, 3, 2, HandType::FlushFive,     Enhancement::None,  0},

    // Tarots (exact positions in tarots.png rows 0..2)
    {ConsumableId::TheEmpress,       ConsumableKind::Tarot,  "The Empress",        "2 cards -> Mult (+4 Mult)",          3, 3, 0, HandType::None,          Enhancement::Mult,  2},
    {ConsumableId::TheHierophant,    ConsumableKind::Tarot,  "The Hierophant",     "2 cards -> Bonus (+30 Chips)",       3, 5, 0, HandType::None,          Enhancement::Bonus, 2},
    {ConsumableId::TheLovers,        ConsumableKind::Tarot,  "The Lovers",         "1 card -> Wild (any suit)",          3, 6, 0, HandType::None,          Enhancement::Wild,  1},
    {ConsumableId::Justice,          ConsumableKind::Tarot,  "Justice",            "1 card -> Glass (X2 Mult)",          3, 8, 0, HandType::None,          Enhancement::Glass, 1},
    {ConsumableId::TheTower,         ConsumableKind::Tarot,  "The Tower",          "1 card -> Stone (+50 Chips)",        3, 6, 1, HandType::None,          Enhancement::Stone, 1},
    {ConsumableId::TheHermit,        ConsumableKind::Tarot,  "The Hermit",         "Double money (max +$20)",            3, 9, 0, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Temperance,       ConsumableKind::Tarot,  "Temperance",         "Gain Joker sell value (max $50)",    3, 4, 1, HandType::None,          Enhancement::None,  0},
    {ConsumableId::TheFool,          ConsumableKind::Tarot,  "The Fool",           "Copy last Tarot/Planet used",        3, 0, 0, HandType::None,          Enhancement::None,  0},
    {ConsumableId::TheMagician,      ConsumableKind::Tarot,  "The Magician",       "2 cards -> Lucky (+20M/+$20)",       3, 1, 0, HandType::None,          Enhancement::Lucky, 2},
    {ConsumableId::TheHighPriestess, ConsumableKind::Tarot,  "The High Priestess", "Create up to 2 Planet cards",        3, 2, 0, HandType::None,          Enhancement::None,  0},
    {ConsumableId::TheEmperor,       ConsumableKind::Tarot,  "The Emperor",        "Create up to 2 Tarot cards",         3, 4, 0, HandType::None,          Enhancement::None,  0},
    {ConsumableId::TheChariot,       ConsumableKind::Tarot,  "The Chariot",        "1 card -> Steel (X1.5 in hand)",     3, 7, 0, HandType::None,          Enhancement::Steel, 1},
    {ConsumableId::WheelOfFortune,   ConsumableKind::Tarot,  "Wheel of Fortune",   "1 in 4: Foil/Holo/Poly Joker",       3, 0, 1, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Strength,         ConsumableKind::Tarot,  "Strength",           "Increase rank of 2 cards by 1",      3, 1, 1, HandType::None,          Enhancement::None,  2},
    {ConsumableId::TheHangedMan,     ConsumableKind::Tarot,  "The Hanged Man",     "Destroy up to 2 selected cards",     3, 2, 1, HandType::None,          Enhancement::None,  2},
    {ConsumableId::Death,            ConsumableKind::Tarot,  "Death",              "2 cards: turn left into right",      3, 3, 1, HandType::None,          Enhancement::None,  2},
    {ConsumableId::TheDevil,         ConsumableKind::Tarot,  "The Devil",          "1 card -> Gold (+$3 in hand)",       3, 5, 1, HandType::None,          Enhancement::Gold,  1},
    {ConsumableId::TheStar,          ConsumableKind::Tarot,  "The Star",           "3 cards -> Diamonds suit",           3, 7, 1, HandType::None,          Enhancement::None,  3},
    {ConsumableId::TheMoon,          ConsumableKind::Tarot,  "The Moon",           "3 cards -> Clubs suit",              3, 8, 1, HandType::None,          Enhancement::None,  3},
    {ConsumableId::TheSun,           ConsumableKind::Tarot,  "The Sun",            "3 cards -> Hearts suit",             3, 9, 1, HandType::None,          Enhancement::None,  3},
    {ConsumableId::Judgement,        ConsumableKind::Tarot,  "Judgement",          "Create a random Joker card",         3, 0, 2, HandType::None,          Enhancement::None,  0},
    {ConsumableId::TheWorld,         ConsumableKind::Tarot,  "The World",          "3 cards -> Spades suit",             3, 1, 2, HandType::None,          Enhancement::None,  3},

    // Spectrals (exact positions in tarots.png rows 2..5)
    {ConsumableId::Familiar,         ConsumableKind::Spectral, "Familiar",         "Destroy 1 card, add 3 Enh faces",    4, 0, 4, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Grim,             ConsumableKind::Spectral, "Grim",             "Destroy 1 card, add 2 Enh Aces",     4, 1, 4, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Incantation,      ConsumableKind::Spectral, "Incantation",      "Destroy 1 card, add 4 Enh numbers",  4, 2, 4, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Talisman,         ConsumableKind::Spectral, "Talisman",         "Add Gold Seal to 1 selected card",   4, 3, 4, HandType::None,          Enhancement::None,  1},
    {ConsumableId::Aura,             ConsumableKind::Spectral, "Aura",             "Add Foil/Holo/Poly to 1 card",       4, 4, 4, HandType::None,          Enhancement::None,  1},
    {ConsumableId::Wraith,           ConsumableKind::Spectral, "Wraith",           "Create a Rare Joker, money -> $0",   4, 5, 4, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Sigil,            ConsumableKind::Spectral, "Sigil",            "All hand cards -> 1 random suit",    4, 6, 4, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Ouija,            ConsumableKind::Spectral, "Ouija",            "All hand cards -> 1 rank, -1 size",  4, 7, 4, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Ectoplasm,        ConsumableKind::Spectral, "Ectoplasm",        "Random Joker -> Negative, -1 size",  4, 8, 4, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Immolate,         ConsumableKind::Spectral, "Immolate",         "Destroy 5 random cards, gain +$20",  4, 9, 4, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Ankh,             ConsumableKind::Spectral, "Ankh",             "Copy 1 Joker, destroy all others",   4, 0, 5, HandType::None,          Enhancement::None,  0},
    {ConsumableId::DejaVu,           ConsumableKind::Spectral, "Deja Vu",          "Add Red Seal to 1 selected card",    4, 1, 5, HandType::None,          Enhancement::None,  1},
    {ConsumableId::Hex,              ConsumableKind::Spectral, "Hex",              "1 Joker -> Poly, destroy others",    4, 2, 5, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Trance,           ConsumableKind::Spectral, "Trance",           "Add Blue Seal to 1 selected card",   4, 3, 5, HandType::None,          Enhancement::None,  1},
    {ConsumableId::Medium,           ConsumableKind::Spectral, "Medium",           "Add Purple Seal to 1 selected card", 4, 4, 5, HandType::None,          Enhancement::None,  1},
    {ConsumableId::Cryptid,          ConsumableKind::Spectral, "Cryptid",          "Create 2 copies of 1 selected card", 4, 5, 5, HandType::None,          Enhancement::None,  1},
    {ConsumableId::TheSoul,          ConsumableKind::Spectral, "The Soul",         "Create a Legendary Joker",           4, 2, 2, HandType::None,          Enhancement::None,  0},
    {ConsumableId::BlackHole,        ConsumableKind::Spectral, "Black Hole",       "Upgrade EVERY poker hand +1 level",  4, 9, 3, HandType::None,          Enhancement::None,  0},
}};

} // namespace

const ConsumableDef& getConsumableDef(ConsumableId id) {
    const size_t idx = static_cast<size_t>(id);
    return kConsumableDefs[idx < kConsumableDefs.size() ? idx : 0];
}

ConsumableId planetForHandType(HandType type) {
    switch (type) {
        case HandType::HighCard:      return ConsumableId::Pluto;
        case HandType::Pair:          return ConsumableId::Mercury;
        case HandType::TwoPair:       return ConsumableId::Uranus;
        case HandType::ThreeOfAKind:  return ConsumableId::Venus;
        case HandType::Straight:      return ConsumableId::Saturn;
        case HandType::Flush:         return ConsumableId::Jupiter;
        case HandType::FullHouse:     return ConsumableId::Earth;
        case HandType::FourOfAKind:   return ConsumableId::Mars;
        case HandType::StraightFlush:
        case HandType::RoyalFlush:    return ConsumableId::Neptune;
        case HandType::FiveOfAKind:   return ConsumableId::PlanetX;
        case HandType::FlushHouse:    return ConsumableId::Ceres;
        case HandType::FlushFive:     return ConsumableId::Eris;
        default:                      return ConsumableId::Pluto;
    }
}

bool isSecretPlanet(ConsumableId id) {
    return id == ConsumableId::PlanetX || id == ConsumableId::Ceres || id == ConsumableId::Eris;
}

int planetStartIndex() { return static_cast<int>(ConsumableId::Pluto); }
int planetCount() { return 12; }
int tarotStartIndex() { return static_cast<int>(ConsumableId::TheEmpress); }
int tarotCount() { return 22; }
int spectralStartIndex() { return static_cast<int>(ConsumableId::Familiar); }
int spectralCount() { return 18; }

namespace {

constexpr std::array<VoucherDef, static_cast<size_t>(VoucherId::Count)> kVoucherDefs = {{
    {VoucherId::Overstock,     "Overstock",      "+1 card slot available in Shop",                10, 0, 0, false, VoucherId::Overstock},
    {VoucherId::OverstockPlus, "Overstock Plus", "+1 additional card slot in Shop",               10, 0, 1, true,  VoucherId::Overstock},
    {VoucherId::ClearanceSale, "Clearance Sale", "All cards and packs in Shop are 25% off",       10, 3, 0, false, VoucherId::ClearanceSale},
    {VoucherId::Liquidation,   "Liquidation",    "All cards and packs in Shop are 50% off",       10, 3, 1, true,  VoucherId::ClearanceSale},
    {VoucherId::Hone,          "Hone",           "Foil, Holo & Polychrome appear 2X more often",  10, 4, 0, false, VoucherId::Hone},
    {VoucherId::GlowUp,        "Glow Up",        "Foil, Holo & Polychrome appear 4X more often",  10, 4, 1, true,  VoucherId::Hone},
    {VoucherId::RerollSurplus, "Reroll Surplus", "Rerolls cost $2 less",                          10, 0, 2, false, VoucherId::RerollSurplus},
    {VoucherId::RerollGlut,    "Reroll Glut",    "Rerolls cost an additional $2 less",            10, 0, 3, true,  VoucherId::RerollSurplus},
    {VoucherId::CrystalBall,   "Crystal Ball",   "+1 consumable slot",                            10, 2, 2, false, VoucherId::CrystalBall},
    {VoucherId::OmenGlobe,     "Omen Globe",     "+1 extra Tarot choice in Arcana Packs",         10, 2, 3, true,  VoucherId::CrystalBall},
    {VoucherId::Grabber,       "Grabber",        "Permanently gain +1 hand per round",            10, 5, 0, false, VoucherId::Grabber},
    {VoucherId::NachoTong,     "Nacho Tong",     "Permanently gain +1 extra hand per round",      10, 5, 1, true,  VoucherId::Grabber},
    {VoucherId::Wasteful,      "Wasteful",       "Permanently gain +1 discard per round",         10, 6, 0, false, VoucherId::Wasteful},
    {VoucherId::Recyclomancy,  "Recyclomancy",   "Permanently gain +1 extra discard per round",   10, 6, 1, true,  VoucherId::Wasteful},
    {VoucherId::SeedMoney,     "Seed Money",     "Raise interest cap per round to $10",           10, 1, 2, false, VoucherId::SeedMoney},
    {VoucherId::MoneyTree,     "Money Tree",     "Raise interest cap per round to $20",           10, 1, 3, true,  VoucherId::SeedMoney},
    {VoucherId::PaintBrush,    "Paint Brush",    "+1 hand size",                                  10, 7, 2, false, VoucherId::PaintBrush},
    {VoucherId::Palette,       "Palette",        "+1 additional hand size",                       10, 7, 3, true,  VoucherId::PaintBrush},
    {VoucherId::Telescope,     "Telescope",      "Celestial Packs include most-played Planet",    10, 3, 2, false, VoucherId::Telescope},
    {VoucherId::Observatory,   "Observatory",    "Most-played Planet grants +1 extra level",      10, 3, 3, true,  VoucherId::Telescope},
    {VoucherId::Hieroglyph,    "Hieroglyph",     "-1 Ante, -1 hand each round",                   10, 5, 2, false, VoucherId::Hieroglyph},
    {VoucherId::Petroglyph,    "Petroglyph",     "-1 Ante, -1 discard each round",                10, 5, 3, true,  VoucherId::Hieroglyph},
    {VoucherId::Blank,         "Blank",          "Does nothing? Unlocks Antimatter",              10, 7, 0, false, VoucherId::Blank},
    {VoucherId::Antimatter,    "Antimatter",     "+1 Joker slot",                                 10, 7, 1, true,  VoucherId::Blank},
}};

constexpr std::array<BoosterPackDef, static_cast<size_t>(BoosterPackType::Count)> kBoosterPackDefs = {{
    {BoosterPackType::Arcana,         BoosterPackFamily::Arcana,    "Arcana Pack",         "Choose 1 of up to 3 Tarot cards",      4, 3, 1, 0, 0},
    {BoosterPackType::JumboArcana,    BoosterPackFamily::Arcana,    "Jumbo Arcana Pack",   "Choose 1 of up to 5 Tarot cards",      6, 5, 1, 0, 2},
    {BoosterPackType::MegaArcana,     BoosterPackFamily::Arcana,    "Mega Arcana Pack",    "Choose 2 of up to 5 Tarot cards",      8, 5, 2, 2, 2},
    {BoosterPackType::Celestial,      BoosterPackFamily::Celestial, "Celestial Pack",      "Choose 1 of up to 3 Planet cards",     4, 3, 1, 0, 1},
    {BoosterPackType::JumboCelestial, BoosterPackFamily::Celestial, "Jumbo Celestial",     "Choose 1 of up to 5 Planet cards",     6, 5, 1, 0, 3},
    {BoosterPackType::MegaCelestial,  BoosterPackFamily::Celestial, "Mega Celestial",      "Choose 2 of up to 5 Planet cards",     8, 5, 2, 2, 3},
    {BoosterPackType::Standard,       BoosterPackFamily::Standard,  "Standard Pack",       "Choose 1 of 3 Playing cards for deck", 4, 3, 1, 0, 6},
    {BoosterPackType::JumboStandard,  BoosterPackFamily::Standard,  "Jumbo Standard",      "Choose 1 of 5 Playing cards for deck", 6, 5, 1, 0, 7},
    {BoosterPackType::MegaStandard,   BoosterPackFamily::Standard,  "Mega Standard",       "Choose 2 of 5 Playing cards for deck", 8, 5, 2, 2, 7},
    {BoosterPackType::Buffoon,        BoosterPackFamily::Buffoon,   "Buffoon Pack",        "Choose 1 of up to 2 Joker cards",      4, 2, 1, 0, 8},
    {BoosterPackType::JumboBuffoon,   BoosterPackFamily::Buffoon,   "Jumbo Buffoon",       "Choose 1 of up to 4 Joker cards",      6, 4, 1, 2, 8},
    {BoosterPackType::MegaBuffoon,    BoosterPackFamily::Buffoon,   "Mega Buffoon",        "Choose 2 of up to 4 Joker cards",      8, 4, 2, 3, 8},
    {BoosterPackType::Spectral,       BoosterPackFamily::Spectral,  "Spectral Pack",       "Choose 1 of up to 2 Spectral cards",   4, 2, 1, 0, 4},
    {BoosterPackType::JumboSpectral,  BoosterPackFamily::Spectral,  "Jumbo Spectral",      "Choose 1 of up to 4 Spectral cards",   6, 4, 1, 2, 4},
    {BoosterPackType::MegaSpectral,   BoosterPackFamily::Spectral,  "Mega Spectral",       "Choose 2 of up to 4 Spectral cards",   8, 4, 2, 3, 4},
}};

} // namespace

const VoucherDef& getVoucherDef(VoucherId id) {
    const size_t idx = static_cast<size_t>(id);
    return kVoucherDefs[idx < kVoucherDefs.size() ? idx : 0];
}

const BoosterPackDef& getBoosterPackDef(BoosterPackType type) {
    const size_t idx = static_cast<size_t>(type);
    return kBoosterPackDefs[idx < kBoosterPackDefs.size() ? idx : 0];
}

namespace {

constexpr std::array<SkipTagDef, static_cast<size_t>(SkipTagId::Count)> kSkipTagDefs = {{
    {SkipTagId::Uncommon,    "Uncommon Tag",   "Free Uncommon Joker in shop",  0, 0},
    {SkipTagId::Rare,        "Rare Tag",       "Free Rare Joker in shop",      1, 0},
    {SkipTagId::Negative,    "Negative Tag",   "Free Negative Joker in shop",  2, 0},
    {SkipTagId::Foil,        "Foil Tag",       "Free Foil Joker in shop",      3, 0},
    {SkipTagId::Holographic, "Holo Tag",       "Free Holo Joker in shop",      0, 1},
    {SkipTagId::Polychrome,  "Poly Tag",       "Free Poly Joker in shop",      1, 1},
    {SkipTagId::Coupon,      "Coupon Tag",     "Next shop cards & packs $0",   4, 0},
    {SkipTagId::Double,      "Double Tag",     "Copies next selected Tag",     5, 0},
    {SkipTagId::Investment,  "Investment Tag", "+$25 after Boss Blind",        2, 1},
    {SkipTagId::TopUp,       "Top-Up Tag",     "Create up to 2 Common Jokers", 4, 1},
    {SkipTagId::Juggle,      "Juggle Tag",     "+3 hand size next round",      5, 1},
    {SkipTagId::Boss,        "Boss Tag",       "Rerolls this Ante's Boss",     0, 2},
    {SkipTagId::Charm,       "Charm Tag",      "Free Mega Arcana Pack",        2, 2},
    {SkipTagId::Meteor,      "Meteor Tag",     "Free Mega Celestial Pack",     3, 2},
    {SkipTagId::Standard,    "Standard Tag",   "Free Mega Standard Pack",      1, 2},
    {SkipTagId::Buffoon,     "Buffoon Tag",    "Free Mega Buffoon Pack",       4, 2},
    {SkipTagId::Orbital,     "Orbital Tag",    "+3 levels to random hand",     5, 2},
    {SkipTagId::Speed,       "Speed Tag",      "+$5 per Blind skipped",        0, 3},
    {SkipTagId::Economy,     "Economy Tag",    "Double money (max +$40)",      3, 3},
    {SkipTagId::D6,          "D6 Tag",         "Next shop rerolls start $0",   5, 3},
}};

} // namespace

const SkipTagDef& getSkipTagDef(SkipTagId id) {
    const size_t idx = static_cast<size_t>(id);
    return kSkipTagDefs[idx < kSkipTagDefs.size() ? idx : 0];
}

} // namespace balatro
