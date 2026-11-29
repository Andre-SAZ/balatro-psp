#pragma once

#include "card.hpp"
#include "joker.hpp"

#include <array>
#include <cstdint>
#include <string>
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

struct HeldTriggerEvent {
    int cardId = 0;
    int jokerIndex = -1; // -1 for Steel card itself, >= 0 for Baron / Shoot the Moon / Raised Fist
    int multDelta = 0;
    int multNum = 1;
    int multDen = 1;
    std::string label;
};

struct CardTriggerPopup {
    int cardIndex = 0;
    std::string text;
    bool isMult = false;
    bool isGold = false;
};

struct CardScoreStep {
    int cardIndex = 0;
    int triggerIndex = 0;       // 0 = primary, >= 1 = retrigger ("Again!")
    int retriggerJokerIdx = -1; // >= 0 if caused by a retrigger Joker, -1 if Red Seal
    bool debuffed = false;
    int chipsDelta = 0;
    int multDelta = 0;
    int multNum = 1;
    int multDen = 1;
    std::vector<CardTriggerPopup> popups;
    std::vector<JokerTriggerEvent> jokerEvents;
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
    std::vector<HeldTriggerEvent> heldEvents;
    std::vector<CardTriggerPopup> cardPopups;
    std::vector<CardScoreStep> cardSteps;
};

using HandLevelTable = std::array<HandLevel, static_cast<size_t>(HandType::Count)>;

struct HandEvalRules {
    bool fourFingers = false; // Flushes and Straights can be made with 4 cards
    bool shortcut = false;    // Straights allow gaps of 1 rank
    bool smeared = false;     // Hearts/Diamonds same suit; Spades/Clubs same suit
    bool splash = false;      // Every played card counts in scoring
};

HandLevelTable createDefaultHandLevels();
const char* handTypeName(HandType type);
HandEvalRules extractHandEvalRules(const std::vector<JokerInstance>& jokers, int disabledJokerIndex = -1);
HandEvaluation evaluateHand(const std::vector<Card>& playedCards,
                            const HandEvalRules& rules = HandEvalRules{});

ScoreBreakdown calculateHandScore(const std::vector<Card>& playedCards,
                                  const HandLevelTable& levels,
                                  const std::vector<JokerInstance>& jokers = {},
                                  int handsLeftAfterPlay = 1,
                                  int discardsLeft = 0,
                                  const JokerScoringContext* jokerCtx = nullptr);

} // namespace balatro
