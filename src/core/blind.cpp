#include "blind.hpp"

#include <array>
#include <vector>

namespace balatro {

namespace {

struct BossMeta {
    BossEffect effect;
    const char* name;
    const char* description;
    int minAnte;
    int scoreMult; // Multiplier over base Ante chips (1, 2, 4, or 6)
    bool finisher;
    int chipIconIndex;
};

constexpr std::array<BossMeta, 28> kBossTable = {{
    {BossEffect::TheHook,      "The Hook",      "Discards 2 random cards per hand",     1, 2, false, 7},
    {BossEffect::TheClub,      "The Club",      "All Clubs are debuffed",               1, 2, false, 4},
    {BossEffect::ThePsychic,   "The Psychic",   "Must play 5 cards",                    1, 2, false, 12},
    {BossEffect::TheGoad,      "The Goad",      "All Spades are debuffed",              1, 2, false, 13},
    {BossEffect::TheWindow,    "The Window",    "All Diamonds are debuffed",            1, 2, false, 6},
    {BossEffect::TheManacle,   "The Manacle",   "-1 Hand Size",                         1, 2, false, 8},
    {BossEffect::TheWall,      "The Wall",      "Extra Large Blind (4x)",               2, 4, false, 9},
    {BossEffect::TheHead,      "The Head",      "All Hearts are debuffed",              1, 2, false, 21},
    {BossEffect::TheHouse,     "The House",     "First hand drawn face down",           2, 2, false, 3},
    {BossEffect::TheOx,        "The Ox",        "Most played hand sets money to $0",    6, 2, false, 2},
    {BossEffect::TheArm,       "The Arm",       "Decrease level of played hand",        2, 2, false, 11},
    {BossEffect::TheFish,      "The Fish",      "Cards drawn face down after play",     2, 2, false, 5},
    {BossEffect::TheWater,     "The Water",     "Start with 0 discards",                2, 2, false, 14},
    {BossEffect::TheMouth,     "The Mouth",     "Play only 1 hand type this round",     2, 2, false, 18},
    {BossEffect::ThePlant,     "The Plant",     "All face cards are debuffed",          4, 2, false, 19},
    {BossEffect::TheSerpent,   "The Serpent",   "After Play/Discard, draw 3 cards",     5, 2, false, 15},
    {BossEffect::ThePillar,    "The Pillar",    "Cards played this Ante are debuffed",  1, 2, false, 16},
    {BossEffect::TheNeedle,    "The Needle",    "Play only 1 hand",                     2, 1, false, 20},
    {BossEffect::TheTooth,     "The Tooth",     "Lose $1 per card played",              3, 2, false, 22},
    {BossEffect::TheFlint,     "The Flint",     "Base Chips and Mult are halved",       2, 2, false, 24},
    {BossEffect::TheMark,      "The Mark",      "All face cards drawn face down",       2, 2, false, 23},
    {BossEffect::TheEye,       "The Eye",       "No repeat hand types this round",      3, 2, false, 17},
    {BossEffect::TheWheel,     "The Wheel",     "1 in 7 cards drawn face down",         2, 2, false, 10},
    // Ante 8 Finisher Blinds
    {BossEffect::VioletVessel, "Violet Vessel", "Very Large Blind (6x)",                8, 6, true,  29},
    {BossEffect::AmberAcorn,   "Amber Acorn",   "Flips and shuffles all Jokers",        8, 2, true,  27},
    {BossEffect::VerdantLeaf,  "Verdant Leaf",  "All cards debuffed until Joker sold",  8, 2, true,  28},
    {BossEffect::CrimsonHeart, "Crimson Heart", "One random Joker disabled each hand",  8, 2, true,  25},
    {BossEffect::CeruleanBell, "Cerulean Bell", "Forces 1 card to always be selected",  8, 2, true,  26},
}};

const BossMeta& findBossMeta(BossEffect effect) {
    for (const auto& m : kBossTable) {
        if (m.effect == effect) return m;
    }
    return kBossTable[0];
}

} // namespace

int64_t getAnteBaseChips(int ante, int stakeLevel) {
    static constexpr int64_t kWhiteBase[8] = {
        300, 800, 2000, 5000, 11000, 20000, 35000, 50000
    };
    static constexpr int64_t kGreenBase[8] = {
        300, 900, 2600, 8000, 20000, 36000, 60000, 100000
    };
    static constexpr int64_t kPurpleBase[8] = {
        300, 1000, 3200, 9000, 25000, 60000, 110000, 200000
    };
    const int64_t* table = (stakeLevel >= 5) ? kPurpleBase : ((stakeLevel >= 2) ? kGreenBase : kWhiteBase);
    if (ante <= 1) return table[0];
    if (ante <= 8) return table[ante - 1];

    int64_t score = table[7];
    for (int a = 9; a <= ante; ++a) {
        score = score * 2 + (score / 5);
    }
    return score;
}

bool isFinisherBoss(BossEffect effect) {
    if (effect == BossEffect::None) return false;
    return findBossMeta(effect).finisher;
}

int bossMinAnte(BossEffect effect) {
    if (effect == BossEffect::None) return 1;
    return findBossMeta(effect).minAnte;
}

BossEffect rollRandomBoss(int ante, uint32_t usedBossMask, std::mt19937& rng) {
    const int effAnte = ante < 1 ? 1 : ante;
    const bool wantFinisher = (effAnte % 8 == 0);

    std::vector<BossEffect> eligible;
    std::vector<BossEffect> fallback;
    for (const auto& m : kBossTable) {
        if (m.finisher != wantFinisher) continue;
        if (!wantFinisher && m.minAnte > effAnte) continue;
        fallback.push_back(m.effect);
        const uint32_t bit = 1u << static_cast<uint32_t>(m.effect);
        if ((usedBossMask & bit) == 0) {
            eligible.push_back(m.effect);
        }
    }

    const auto& pool = eligible.empty() ? fallback : eligible;
    if (pool.empty()) return BossEffect::TheHook;
    std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
    return pool[dist(rng)];
}

BlindInfo createBlindInfo(int ante, BlindType type, BossEffect forcedBoss, int stakeLevel) {
    BlindInfo info{};
    info.ante = ante < 1 ? 1 : ante;
    info.type = type;
    info.bossEffect = BossEffect::None;

    const int64_t base = getAnteBaseChips(info.ante, stakeLevel);

    switch (type) {
        case BlindType::Small:
            info.name = "Small Blind";
            info.description = "No special effect";
            info.targetScore = base;
            info.rewardMoney = (stakeLevel >= 1) ? 0 : 3; // Red Stake+: $0 Small Blind reward
            info.chipIconIndex = 0;
            break;
        case BlindType::Big:
            info.name = "Big Blind";
            info.description = "1.5x Base Score";
            info.targetScore = (base * 3) / 2;
            info.rewardMoney = 4;
            info.chipIconIndex = 1;
            break;
        case BlindType::Boss: {
            const BossMeta& meta = findBossMeta(forcedBoss);
            info.name = meta.name;
            info.description = meta.description;
            info.bossEffect = meta.effect;
            info.targetScore = base * meta.scoreMult;
            info.rewardMoney = meta.finisher ? 8 : 5;
            info.chipIconIndex = meta.chipIconIndex;
            break;
        }
    }

    return info;
}

BlindInfo createBlindInfo(int ante, BlindType type, int stakeLevel) {
    if (type != BlindType::Boss) {
        return createBlindInfo(ante, type, BossEffect::None, stakeLevel);
    }
    static constexpr BossEffect kDefaultCycle[8] = {
        BossEffect::TheHook,
        BossEffect::TheClub,
        BossEffect::ThePsychic,
        BossEffect::TheGoad,
        BossEffect::TheWindow,
        BossEffect::TheManacle,
        BossEffect::TheWall,
        BossEffect::VioletVessel
    };
    const int effAnte = ante < 1 ? 1 : ante;
    return createBlindInfo(effAnte, BlindType::Boss, kDefaultCycle[(effAnte - 1) % 8], stakeLevel);
}

bool isCardDebuffedByBlind(const Card& card, const BlindInfo& blind, bool pareidolia, bool smeared) {
    if (blind.bossEffect == BossEffect::VerdantLeaf) {
        return true;
    }
    if (card.enhancement == Enhancement::Stone) return false;
    auto suitMatch = [&](Suit target) {
        if (card.enhancement == Enhancement::Wild) return true;
        if (card.suit == target) return true;
        if (smeared) {
            const bool cRed = (card.suit == Suit::Hearts || card.suit == Suit::Diamonds);
            const bool tRed = (target == Suit::Hearts || target == Suit::Diamonds);
            return cRed == tRed;
        }
        return false;
    };
    switch (blind.bossEffect) {
        case BossEffect::TheClub:
            return suitMatch(Suit::Clubs);
        case BossEffect::TheGoad:
            return suitMatch(Suit::Spades);
        case BossEffect::TheWindow:
            return suitMatch(Suit::Diamonds);
        case BossEffect::TheHead:
            return suitMatch(Suit::Hearts);
        case BossEffect::ThePlant:
            return pareidolia || card.isFaceCard();
        default:
            return false;
    }
}

} // namespace balatro
