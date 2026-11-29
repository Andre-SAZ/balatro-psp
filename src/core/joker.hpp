#pragma once

#include "card.hpp"
#include "joker_catalog.hpp"

#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace balatro {

enum class HandType : uint8_t;
struct HandEvaluation;

struct JokerInstance {
    JokerId id = JokerId::Joker;
    Edition edition = Edition::Base;

    // Persistent per-Joker runtime state for scaling, decaying, and stateful Jokers
    int32_t bonusChips = 0;        // Runner, Square, Wee, Castle, Ice Cream (starts 100)
    int32_t bonusMult = 0;         // Green Joker, Ride the Bus, Spare Trousers, Flash, Red Card, Ceremonial, Popcorn (starts 20)
    int32_t xMultHundredths = 100; // 100 = X1.00 (Constellation, Hologram, Vampire, Madness, Campfire, Obelisk, Glass, LuckyCat, HitTheRoad, Canio, Yorick, Ramen starts 200)
    int32_t counter = 0;           // Loyalty Card (5), Yorick (23), Turtle Bean (5), Rocket (1), Seltzer (10), Invisible (0)
    int32_t extraSellValue = 0;    // Egg (+$3/round), Gift Card (+$1/round)
    int32_t targetSuitOrRank = 0;  // Castle/Ancient suit, Mail rank, Todo List hand, Idol card

    // Stake stickers (Black/Orange/Gold Stake)
    bool eternal = false;          // Cannot be sold or destroyed
    int8_t perishableRounds = -1;  // -1 = not perishable, 1..5 = rounds left, 0 = perished (debuffed)
    bool rental = false;           // Costs $1 in Shop, -$3 at end of round

    JokerInstance(JokerId id_ = JokerId::Joker, Edition edition_ = Edition::Base);

    const JokerDef& def() const;
    int sellValue() const;
    bool isPerished() const { return perishableRounds == 0; }
};

int editionExtraCost(Edition edition);

struct JokerScoringContext {
    int remainingDeckCards = 0;       // Blue Joker (+2 Chips per remaining card in draw pile)
    int fullDeckSize = 52;            // Erosion (+4 Mult per card below 52)
    int steelCardsInDeck = 0;         // Steel Joker (+X0.2 per Steel card)
    int stoneCardsInDeck = 0;         // Stone Joker (+25 Chips per Stone card)
    int enhancedCardsInDeck = 0;      // Driver's License (X3 if >= 16)
    int money = 0;                    // Bull (+2 Chips/$1), Bootstraps (+2 Mult/$5)
    int tarotsUsedThisRun = 0;        // Fortune Teller (+1 Mult/Tarot)
    int blindsSkippedThisRun = 0;     // Throwback (+X0.25/Blind skipped)
    int handTimesPlayed = 0;          // Supernova (+timesPlayed Mult, including current hand)
    bool handPlayedThisRound = false; // Card Sharp (X3 if already played this round)
    int maxJokerSlots = 5;            // Joker Stencil
    const std::vector<Card>* heldCards = nullptr; // Cards remaining in hand (Baron, Shoot the Moon, Raised Fist, Steel, Blackboard)
    std::mt19937* rng = nullptr;      // Non-null during actual hand play (Lucky card rolls)
    int probMult = 1;                 // Oops! All 6s probability multiplier (1, 2, 4, ...)
    int* outMoneyEarned = nullptr;    // Money earned during card scoring (Gold Seal, Lucky +$20)
    int* outLuckyTriggers = nullptr;  // Count of Lucky triggers during scoring (Lucky Cat)
    bool halveBaseChipsMult = false;  // The Flint Boss Blind (base chips & mult halved)
    int disabledJokerIndex = -1;      // Crimson Heart Boss Blind (disables 1 random Joker each hand)
    bool balanceChipsMult = false;    // Plasma Deck (balances Chips & Mult to their average)
    const std::vector<Card>* playedCards = nullptr; // Played cards for Flower Pot & Seeing Double
};

struct JokerTriggerEvent {
    int jokerIndex = 0;       // Index in owned jokers (left-to-right)
    int cardIndex = -1;       // >= 0 if triggered during a specific card scoring, -1 if end-of-hand
    int chipsDelta = 0;
    int multDelta = 0;
    int multNum = 1;          // Rational multiplier (e.g. 2/1 for X2, 3/2 for X1.5)
    int multDen = 1;
    int moneyDelta = 0;       // Rough Gem (+$1), Golden Ticket (+$4), Business Card (+$2)
    bool isGold = false;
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

// Retrigger counts for played cards and held-in-hand cards
int countPlayedCardRetriggers(const std::vector<JokerInstance>& jokers,
                              const Card& scoredCard,
                              bool isFirstScoringCard,
                              int handsLeftAfterPlay,
                              int disabledJokerIndex = -1,
                              std::vector<int>* outRetriggerJokers = nullptr);

int countHeldCardRetriggers(const std::vector<JokerInstance>& jokers,
                            int disabledJokerIndex = -1);

// Evaluated left-to-right for each scored card
void applyJokerCardHooks(const std::vector<JokerInstance>& jokers,
                         const Card& scoredCard,
                         int scoredCardIdx,
                         int64_t& chips,
                         int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents,
                         bool isFirstFaceCard = true,
                         const JokerScoringContext* ctx = nullptr);

// Evaluated left-to-right for each card held in hand (Baron, Shoot the Moon, Raised Fist)
void applyJokerHeldCardHooks(const std::vector<JokerInstance>& jokers,
                             const Card& heldCard,
                             int heldCardIdx,
                             bool isLowestHeldCard,
                             int64_t& chips,
                             int64_t& mult,
                             std::vector<JokerTriggerEvent>& outEvents,
                             int disabledJokerIndex = -1);

// Evaluated left-to-right after all cards are scored
void applyJokerHandHooks(const std::vector<JokerInstance>& jokers,
                         const HandEvaluation& eval,
                         int playedCardCount,
                         int handsLeftAfterPlay,
                         int discardsLeft,
                         int64_t& chips,
                         int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents,
                         const JokerScoringContext* ctx = nullptr);

} // namespace balatro
