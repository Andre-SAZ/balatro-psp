#include "consumable.hpp"

#include <array>

namespace balatro {

namespace {

constexpr std::array<ConsumableDef, static_cast<size_t>(ConsumableId::Count)> kConsumableDefs = {{
    // Planets (exact positions in tarots.png row 3)
    {ConsumableId::Pluto,         ConsumableKind::Planet, "Pluto",          "Lvl up High Card (+10/+1)",      3, 8, 3, HandType::HighCard,      Enhancement::None, 0},
    {ConsumableId::Mercury,       ConsumableKind::Planet, "Mercury",        "Lvl up Pair (+15/+1)",           3, 0, 3, HandType::Pair,          Enhancement::None, 0},
    {ConsumableId::Uranus,        ConsumableKind::Planet, "Uranus",         "Lvl up Two Pair (+20/+1)",       3, 6, 3, HandType::TwoPair,       Enhancement::None, 0},
    {ConsumableId::Venus,         ConsumableKind::Planet, "Venus",          "Lvl up 3 of a Kind (+20/+2)",    3, 1, 3, HandType::ThreeOfAKind,  Enhancement::None, 0},
    {ConsumableId::Saturn,        ConsumableKind::Planet, "Saturn",         "Lvl up Straight (+30/+3)",       3, 5, 3, HandType::Straight,      Enhancement::None, 0},
    {ConsumableId::Jupiter,       ConsumableKind::Planet, "Jupiter",        "Lvl up Flush (+15/+2)",          3, 4, 3, HandType::Flush,         Enhancement::None, 0},
    {ConsumableId::Earth,         ConsumableKind::Planet, "Earth",          "Lvl up Full House (+25/+2)",     3, 2, 3, HandType::FullHouse,     Enhancement::None, 0},
    {ConsumableId::Mars,          ConsumableKind::Planet, "Mars",           "Lvl up 4 of a Kind (+30/+3)",    3, 3, 3, HandType::FourOfAKind,   Enhancement::None, 0},
    {ConsumableId::Neptune,       ConsumableKind::Planet, "Neptune",        "Lvl up Str. Flush (+40/+4)",     3, 7, 3, HandType::StraightFlush, Enhancement::None, 0},

    // Tarots (exact positions in tarots.png rows 0..1)
    {ConsumableId::TheEmpress,    ConsumableKind::Tarot,  "The Empress",    "2 cards -> Mult (+4 Mult)",      3, 3, 0, HandType::None,          Enhancement::Mult,  2},
    {ConsumableId::TheHierophant, ConsumableKind::Tarot,  "The Hierophant", "2 cards -> Bonus (+30 Chips)",   3, 5, 0, HandType::None,          Enhancement::Bonus, 2},
    {ConsumableId::TheLovers,     ConsumableKind::Tarot,  "The Lovers",     "1 card -> Wild (any suit)",      3, 6, 0, HandType::None,          Enhancement::Wild,  1},
    {ConsumableId::Justice,       ConsumableKind::Tarot,  "Justice",        "1 card -> Glass (X2 Mult)",      3, 8, 0, HandType::None,          Enhancement::Glass, 1},
    {ConsumableId::TheTower,      ConsumableKind::Tarot,  "The Tower",      "1 card -> Stone (+50 Chips)",    3, 6, 1, HandType::None,          Enhancement::Stone, 1},
    {ConsumableId::TheHermit,     ConsumableKind::Tarot,  "The Hermit",     "Double money (max +$20)",        3, 9, 0, HandType::None,          Enhancement::None,  0},
    {ConsumableId::Temperance,    ConsumableKind::Tarot,  "Temperance",     "Gain Joker sell value (max $50)",3, 4, 1, HandType::None,          Enhancement::None,  0},
}};

} // namespace

const ConsumableDef& getConsumableDef(ConsumableId id) {
    const size_t idx = static_cast<size_t>(id);
    return kConsumableDefs[idx < kConsumableDefs.size() ? idx : 0];
}

int planetStartIndex() { return static_cast<int>(ConsumableId::Pluto); }
int planetCount() { return 9; }
int tarotStartIndex() { return static_cast<int>(ConsumableId::TheEmpress); }
int tarotCount() { return 7; }

} // namespace balatro
