#pragma once

#include "card.hpp"
#include "joker.hpp"

#include <array>
#include <cstdint>
#include <vector>

namespace balatro {

enum class HandType : uint8_t {
    None = 0,
    HighCard,
    Pair,
    TwoPair,
    ThreeOfAKind,
    Straight,
    Flush,
    FullHouse,
    FourOfAKind,
    StraightFlush,
    RoyalFlush,
    FiveOfAKind,
    FlushHouse,
    FlushFive,
    Count
};

struct HandLevel {
    int level = 1;
    int baseChips = 0;
    int baseMult = 0;
    int chipsPerLevel = 0;
    int multPerLevel = 0;
    int timesPlayed = 0;

    int chips() const { return baseChips + (level - 1) * chipsPerLevel; }
    int mult() const { return baseMult + (level - 1) * multPerLevel; }
};

struct HandEvaluation {
    HandType type = HandType::None;
    const char* displayName = "";
    // Indices into the playedCards vector that contribute to scoring
    std::vector<int> scoringIndices;
};

struct ScoreBreakdown {
    HandEvaluation eval;
    int handLevel = 1;
    int64_t baseChips = 0;
    int64_t baseMult = 0;
    int64_t finalChips = 0;
    int64_t finalMult = 0;
    int64_t totalScore = 0;
    std::vector<JokerTriggerEvent> jokerEvents;
};

using HandLevelTable = std::array<HandLevel, static_cast<size_t>(HandType::Count)>;

HandLevelTable createDefaultHandLevels();
const char* handTypeName(HandType type);
HandEvaluation evaluateHand(const std::vector<Card>& playedCards);

ScoreBreakdown calculateHandScore(const std::vector<Card>& playedCards,
                                  const HandLevelTable& levels,
                                  const std::vector<JokerInstance>& jokers = {},
                                  int handsLeftAfterPlay = 1,
                                  int discardsLeft = 0);

} // namespace balatro
