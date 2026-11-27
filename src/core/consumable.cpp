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
    {ConsumableId::PlanetX,          ConsumableKind::Planet, "Planet X",           "Lvl up Five of a Kind (+35/+3)",     3, 9, 3, HandType::FiveOfAKind,   Enhancement::None,  0},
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

} // namespace balatro
