#pragma once

#include "card.hpp"
#include "joker_catalog.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace balatro {

enum class HandType : uint8_t;
struct HandEvaluation;

struct JokerInstance {
    JokerId id = JokerId::Joker;

    const JokerDef& def() const;
    int sellValue() const;
};

struct JokerTriggerEvent {
    int jokerIndex = 0;       // Index in owned jokers (left-to-right)
    int cardIndex = -1;       // >= 0 if triggered during a specific card scoring, -1 if end-of-hand
    int chipsDelta = 0;
    int multDelta = 0;
    int multNum = 1;          // Rational multiplier (e.g. 2/1 for X2, 3/2 for X1.5)
    int multDen = 1;
    std::string label;
};

const JokerDef& getJokerDef(JokerId id);
int totalJokerCount();

bool handContainsPair(HandType type);
bool handContainsTwoPair(HandType type);
bool handContainsThreeOfAKind(HandType type);
bool handContainsStraight(HandType type);
bool handContainsFlush(HandType type);
bool handContainsFourOfAKind(HandType type);

// Evaluated left-to-right for each scored card
void applyJokerCardHooks(const std::vector<JokerInstance>& jokers,
                         const Card& scoredCard,
                         int scoredCardIdx,
                         int64_t& chips,
                         int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents);

// Evaluated left-to-right after all cards are scored
void applyJokerHandHooks(const std::vector<JokerInstance>& jokers,
                         const HandEvaluation& eval,
                         int playedCardCount,
                         int handsLeftAfterPlay,
                         int discardsLeft,
                         int64_t& chips,
                         int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents);

} // namespace balatro
