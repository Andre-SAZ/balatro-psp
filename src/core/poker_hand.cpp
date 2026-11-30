#include "poker_hand.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace balatro {

HandLevelTable createDefaultHandLevels() {
    HandLevelTable table{};
    auto set = [&](HandType t, int chips, int mult, int dChips, int dMult) {
        table[static_cast<size_t>(t)] = HandLevel{1, chips, mult, dChips, dMult, 0};
    };

    // Authentic Balatro base hand values and Planet card scaling
    set(HandType::HighCard,       5,  1, 10, 1);
    set(HandType::Pair,          10,  2, 15, 1);
    set(HandType::TwoPair,       20,  2, 20, 1);
    set(HandType::ThreeOfAKind,  30,  3, 20, 2);
    set(HandType::Straight,      30,  4, 30, 3);
    set(HandType::Flush,         35,  4, 15, 2);
    set(HandType::FullHouse,     40,  4, 25, 2);
    set(HandType::FourOfAKind,   60,  7, 30, 3);
    set(HandType::StraightFlush,100,  8, 40, 4);
    set(HandType::RoyalFlush,   100,  8, 40, 4);
    set(HandType::FiveOfAKind,  120, 12, 35, 3);
    set(HandType::FlushHouse,   140, 14, 40, 4);
    set(HandType::FlushFive,    160, 16, 50, 3);
    return table;
}

const char* handTypeName(HandType type) {
    switch (type) {
        case HandType::None:          return "";
        case HandType::HighCard:      return "High Card";
        case HandType::Pair:          return "Pair";
        case HandType::TwoPair:       return "Two Pair";
        case HandType::ThreeOfAKind:  return "Three of a Kind";
        case HandType::Straight:      return "Straight";
        case HandType::Flush:         return "Flush";
        case HandType::FullHouse:     return "Full House";
        case HandType::FourOfAKind:   return "Four of a Kind";
        case HandType::StraightFlush: return "Straight Flush";
        case HandType::RoyalFlush:    return "Royal Flush";
        case HandType::FiveOfAKind:   return "Five of a Kind";
        case HandType::FlushHouse:    return "Flush House";
        case HandType::FlushFive:     return "Flush Five";
        case HandType::Count:         return "";
    }
    return "";
}

namespace {

void appendStoneIndices(const std::vector<Card>& cards, std::vector<int>& out) {
    for (int i = 0; i < static_cast<int>(cards.size()); ++i) {
        if (cards[i].enhancement == Enhancement::Stone) {
            if (std::find(out.begin(), out.end(), i) == out.end()) {
                out.push_back(i);
            }
        }
    }
    std::sort(out.begin(), out.end());
}

} // namespace

HandEvalRules extractHandEvalRules(const std::vector<JokerInstance>& jokers, int disabledJokerIndex) {
    HandEvalRules rules{};
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        if (i == disabledJokerIndex || jokers[i].isPerished()) continue;
        const auto& j = jokers[i];
        if (j.id == JokerId::J_FourFingers) rules.fourFingers = true;
        else if (j.id == JokerId::J_Shortcut) rules.shortcut = true;
        else if (j.id == JokerId::J_Smeared) rules.smeared = true;
        else if (j.id == JokerId::J_Splash) rules.splash = true;
    }
    return rules;
}

HandEvaluation evaluateHand(const std::vector<Card>& playedCards, const HandEvalRules& rules) {
    HandEvaluation result{};
    if (playedCards.empty()) {
        return result;
    }

    std::vector<int> activeIdx;
    activeIdx.reserve(playedCards.size());
    for (int i = 0; i < static_cast<int>(playedCards.size()); ++i) {
        if (playedCards[i].enhancement != Enhancement::Stone) {
            activeIdx.push_back(i);
        }
    }

    if (activeIdx.empty()) {
        result.type = HandType::HighCard;
        result.displayName = handTypeName(result.type);
        appendStoneIndices(playedCards, result.scoringIndices);
        return result;
    }

    std::array<std::vector<int>, 13> byRank{};
    for (int idx : activeIdx) {
        byRank[static_cast<int>(playedCards[idx].rank)].push_back(idx);
    }

    struct RankGroup {
        int count;
        int rank;
    };
    std::vector<RankGroup> groups;
    for (int r = 12; r >= 0; --r) {
        if (!byRank[r].empty()) {
            groups.push_back({static_cast<int>(byRank[r].size()), r});
        }
    }
    std::sort(groups.begin(), groups.end(), [](const RankGroup& a, const RankGroup& b) {
        if (a.count != b.count) return a.count > b.count;
        return a.rank > b.rank;
    });

    // Flush detection (supports Four Fingers + Smeared Joker + Wild)
    const int minFlush = rules.fourFingers ? 4 : 5;
    bool isFlush = false;
    std::vector<int> flushIndices;
    if (static_cast<int>(activeIdx.size()) >= minFlush) {
        auto matchesSuitBucket = [&](const Card& c, int bucket) -> bool {
            if (c.enhancement == Enhancement::Wild) return true;
            if (rules.smeared) {
                const bool isRed = (c.suit == Suit::Hearts || c.suit == Suit::Diamonds);
                return (bucket == 0) ? isRed : !isRed;
            }
            return static_cast<int>(c.suit) == bucket;
        };
        const int numBuckets = rules.smeared ? 2 : 4;
        for (int b = 0; b < numBuckets; ++b) {
            std::vector<int> matched;
            for (int idx : activeIdx) {
                if (matchesSuitBucket(playedCards[idx], b)) {
                    matched.push_back(idx);
                }
            }
            if (static_cast<int>(matched.size()) >= minFlush) {
                isFlush = true;
                if (matched.size() > flushIndices.size()) {
                    flushIndices = std::move(matched);
                }
            }
        }
    }

    // Straight detection (supports Four Fingers + Shortcut + Ace-low)
    const int minStraight = rules.fourFingers ? 4 : 5;
    const int maxGap = rules.shortcut ? 2 : 1;
    bool isStraight = false;
    bool isRoyal = false;
    std::vector<int> straightIndices;
    if (static_cast<int>(groups.size()) >= minStraight) {
        // Build unique sorted rank values (with optional Ace-low = -1)
        auto tryStraight = [&](bool aceLow) -> bool {
            struct ValEntry { int val; int origRank; };
            std::vector<ValEntry> vals;
            vals.reserve(groups.size());
            for (const auto& g : groups) {
                int v = (aceLow && g.rank == static_cast<int>(Rank::Ace)) ? -1 : g.rank;
                vals.push_back({v, g.rank});
            }
            std::sort(vals.begin(), vals.end(), [](const ValEntry& a, const ValEntry& b) {
                return a.val < b.val;
            });

            // Find longest run where consecutive difference is <= maxGap
            int bestStart = 0, bestLen = 1;
            int curStart = 0, curLen = 1;
            for (int i = 1; i < static_cast<int>(vals.size()); ++i) {
                if (vals[i].val - vals[i - 1].val <= maxGap) {
                    ++curLen;
                    if (curLen >= bestLen) {
                        bestLen = curLen;
                        bestStart = curStart;
                    }
                } else {
                    curStart = i;
                    curLen = 1;
                }
            }
            if (bestLen >= minStraight) {
                straightIndices.clear();
                for (int i = bestStart; i < bestStart + bestLen; ++i) {
                    for (int idx : byRank[vals[i].origRank]) {
                        straightIndices.push_back(idx);
                    }
                }
                std::sort(straightIndices.begin(), straightIndices.end());
                if (!aceLow && !rules.shortcut && bestLen == 5 &&
                    vals[bestStart].origRank == static_cast<int>(Rank::Ten) &&
                    vals[bestStart + bestLen - 1].origRank == static_cast<int>(Rank::Ace)) {
                    isRoyal = true;
                }
                return true;
            }
            return false;
        };

        if (tryStraight(false)) {
            isStraight = true;
        } else if (tryStraight(true)) {
            isStraight = true;
        }
    }

    const int topCount = groups[0].count;
    const int secondCount = groups.size() > 1 ? groups[1].count : 0;

    if (topCount == 5 && isFlush) {
        result.type = HandType::FlushFive;
        result.scoringIndices = activeIdx;
    } else if (topCount == 3 && secondCount == 2 && isFlush) {
        result.type = HandType::FlushHouse;
        result.scoringIndices = activeIdx;
    } else if (topCount == 5) {
        result.type = HandType::FiveOfAKind;
        result.scoringIndices = activeIdx;
    } else if (isStraight && isFlush) {
        result.type = isRoyal ? HandType::RoyalFlush : HandType::StraightFlush;
        // Union of straightIndices and flushIndices
        result.scoringIndices = straightIndices;
        for (int idx : flushIndices) {
            if (std::find(result.scoringIndices.begin(), result.scoringIndices.end(), idx) ==
                result.scoringIndices.end()) {
                result.scoringIndices.push_back(idx);
            }
        }
        std::sort(result.scoringIndices.begin(), result.scoringIndices.end());
    } else if (topCount == 4) {
        result.type = HandType::FourOfAKind;
        result.scoringIndices = byRank[groups[0].rank];
    } else if (topCount == 3 && secondCount == 2) {
        result.type = HandType::FullHouse;
        result.scoringIndices = activeIdx;
    } else if (isFlush) {
        result.type = HandType::Flush;
        result.scoringIndices = flushIndices;
    } else if (isStraight) {
        result.type = HandType::Straight;
        result.scoringIndices = straightIndices;
    } else if (topCount == 3) {
        result.type = HandType::ThreeOfAKind;
        result.scoringIndices = byRank[groups[0].rank];
    } else if (topCount == 2 && secondCount == 2) {
        result.type = HandType::TwoPair;
        result.scoringIndices = byRank[groups[0].rank];
        const auto& second = byRank[groups[1].rank];
        result.scoringIndices.insert(result.scoringIndices.end(), second.begin(), second.end());
    } else if (topCount == 2) {
        result.type = HandType::Pair;
        result.scoringIndices = byRank[groups[0].rank];
    } else {
        result.type = HandType::HighCard;
        result.scoringIndices.push_back(byRank[groups[0].rank][0]);
    }

    result.displayName = handTypeName(result.type);
    if (rules.splash) {
        result.scoringIndices.clear();
        result.scoringIndices.reserve(playedCards.size());
        for (int i = 0; i < static_cast<int>(playedCards.size()); ++i) {
            result.scoringIndices.push_back(i);
        }
    } else {
        appendStoneIndices(playedCards, result.scoringIndices);
    }
    return result;
}

ScoreBreakdown calculateHandScore(const std::vector<Card>& playedCards,
                                  const HandLevelTable& levels,
                                  const std::vector<JokerInstance>& jokers,
                                  int handsLeftAfterPlay,
                                  int discardsLeft,
                                  const JokerScoringContext* jokerCtx) {
    ScoreBreakdown sb{};
    const int disabledIdx = jokerCtx ? jokerCtx->disabledJokerIndex : -1;
    const HandEvalRules rules = extractHandEvalRules(jokers, disabledIdx);
    sb.eval = evaluateHand(playedCards, rules);
    if (sb.eval.type == HandType::None) {
        return sb;
    }

    const HandType levelKey = (sb.eval.type == HandType::RoyalFlush) ? HandType::StraightFlush : sb.eval.type;
    const HandLevel& hl = levels[static_cast<size_t>(levelKey)];

    sb.handLevel = hl.level;
    sb.baseChips = hl.chips();
    sb.baseMult = hl.mult();
    if (jokerCtx && jokerCtx->halveBaseChipsMult) {
        sb.baseChips = std::max<int64_t>(1, (sb.baseChips + 1) / 2);
        sb.baseMult = std::max<int64_t>(1, (sb.baseMult + 1) / 2);
    }

    int64_t chips = sb.baseChips;
    int64_t mult = sb.baseMult;

    // 1. Score each card left-to-right + retriggers + per-card Joker hooks
    bool hasPareidolia = false;
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        if (i == disabledIdx || jokers[i].isPerished()) continue;
        if (jokers[i].id == JokerId::J_Pareidolia) {
            hasPareidolia = true;
            break;
        }
    }

    int firstFaceIdx = -1;
    for (int idx : sb.eval.scoringIndices) {
        const Card& c = playedCards[idx];
        if (!c.debuffed && c.enhancement != Enhancement::Stone &&
            (hasPareidolia || c.isFaceCard())) {
            firstFaceIdx = idx;
            break;
        }
    }

    double multF = static_cast<double>(mult);
    auto syncMultFromEvents = [&](size_t startIdx) {
        for (size_t k = startIdx; k < sb.jokerEvents.size(); ++k) {
            const auto& ev = sb.jokerEvents[k];
            if (ev.multDelta != 0) {
                multF += static_cast<double>(ev.multDelta);
            }
            if (ev.multNum != ev.multDen && ev.multDen > 0) {
                multF = std::max(1.0, multF * static_cast<double>(ev.multNum) / static_cast<double>(ev.multDen));
            }
        }
        mult = std::max<int64_t>(1, static_cast<int64_t>(std::llround(multF)));
    };

    for (size_t pos = 0; pos < sb.eval.scoringIndices.size(); ++pos) {
        const int idx = sb.eval.scoringIndices[pos];
        const Card& c = playedCards[idx];
        if (c.debuffed) {
            CardScoreStep dStep{};
            dStep.cardIndex = idx;
            dStep.debuffed = true;
            sb.cardSteps.push_back(std::move(dStep));
            continue;
        }
        const bool isFirstScoring = (pos == 0);
        const bool isFirstFace = (idx == firstFaceIdx);
        std::vector<int> retriggerSources;
        if (c.seal == Seal::Red) {
            retriggerSources.push_back(-1); // Red Seal
        }
        if (!jokers.empty()) {
            countPlayedCardRetriggers(jokers, c, isFirstScoring, handsLeftAfterPlay, disabledIdx, &retriggerSources);
        }
        const int triggers = 1 + static_cast<int>(retriggerSources.size());

        for (int t = 0; t < triggers; ++t) {
            CardScoreStep step{};
            step.cardIndex = idx;
            step.triggerIndex = t;
            step.retriggerJokerIdx = (t > 0) ? retriggerSources[t - 1] : -1;

            int stepChips = c.baseChips() + c.bonusChips;
            if (c.enhancement == Enhancement::Bonus) {
                stepChips += 30;
            }
            if (c.edition == Edition::Foil) {
                stepChips += 50;
            }
            chips += stepChips;
            step.chipsDelta = stepChips;

            if (c.enhancement == Enhancement::Mult) {
                multF += 4.0;
                step.multDelta += 4;
                step.popups.push_back(CardTriggerPopup{idx, "+4", true, false});
            } else if (c.enhancement == Enhancement::Glass) {
                multF *= 2.0;
                step.multNum *= 2;
                step.popups.push_back(CardTriggerPopup{idx, "X2", true, false});
            } else if (c.enhancement == Enhancement::Lucky && jokerCtx && jokerCtx->rng) {
                bool luckyHit = false;
                std::uniform_int_distribution<int> multRoll(1, 5);
                if (multRoll(*jokerCtx->rng) <= jokerCtx->probMult) {
                    multF += 20.0;
                    step.multDelta += 20;
                    CardTriggerPopup lp{idx, "+20", true, false};
                    sb.cardPopups.push_back(lp);
                    step.popups.push_back(lp);
                    luckyHit = true;
                }
                std::uniform_int_distribution<int> moneyRoll(1, 15);
                if (moneyRoll(*jokerCtx->rng) <= jokerCtx->probMult) {
                    if (jokerCtx->outMoneyEarned) *jokerCtx->outMoneyEarned += 20;
                    CardTriggerPopup gp{idx, "+$20", false, true};
                    sb.cardPopups.push_back(gp);
                    step.popups.push_back(gp);
                    luckyHit = true;
                }
                if (luckyHit && jokerCtx->outLuckyTriggers) {
                    ++(*jokerCtx->outLuckyTriggers);
                }
            }

            if (c.seal == Seal::Gold && jokerCtx && jokerCtx->outMoneyEarned) {
                *jokerCtx->outMoneyEarned += 3;
                CardTriggerPopup gp{idx, "+$3", false, true};
                sb.cardPopups.push_back(gp);
                step.popups.push_back(gp);
            }

            if (c.edition == Edition::Holographic) {
                multF += 10.0;
                step.multDelta += 10;
                CardTriggerPopup hp{idx, "+10", true, false};
                sb.cardPopups.push_back(hp);
                step.popups.push_back(hp);
            } else if (c.edition == Edition::Polychrome) {
                multF *= 1.5;
                step.multNum *= 3;
                step.multDen *= 2;
                CardTriggerPopup pp{idx, "X1.5", true, false};
                sb.cardPopups.push_back(pp);
                step.popups.push_back(pp);
            }

            mult = std::max<int64_t>(1, static_cast<int64_t>(std::llround(multF)));
            if (!jokers.empty()) {
                const size_t evStart = sb.jokerEvents.size();
                applyJokerCardHooks(jokers, c, idx, chips, mult, sb.jokerEvents, isFirstFace, jokerCtx);
                syncMultFromEvents(evStart);
                for (size_t k = evStart; k < sb.jokerEvents.size(); ++k) {
                    step.jokerEvents.push_back(sb.jokerEvents[k]);
                }
            }
            sb.cardSteps.push_back(std::move(step));
        }
    }

    // 2. Held-in-hand abilities (Steel, Baron, Shoot the Moon, Raised Fist) + Mime & Red Seal retriggers
    if (jokerCtx && jokerCtx->heldCards && !jokerCtx->heldCards->empty()) {
        const auto& held = *jokerCtx->heldCards;
        // Find lowest-ranked non-Stone, non-debuffed card held in hand (rightmost on tie, matching Balatro)
        int lowestIdx = -1;
        int lowestRank = 999;
        for (int i = 0; i < static_cast<int>(held.size()); ++i) {
            if (held[i].debuffed || held[i].enhancement == Enhancement::Stone) continue;
            const int r = static_cast<int>(held[i].rank);
            if (r <= lowestRank) {
                lowestRank = r;
                lowestIdx = i;
            }
        }

        const int baseHeldTriggers = 1 + (jokers.empty() ? 0 : countHeldCardRetriggers(jokers, disabledIdx));
        for (int i = 0; i < static_cast<int>(held.size()); ++i) {
            const Card& hc = held[i];
            if (hc.debuffed) continue;
            const int heldTriggers = baseHeldTriggers + (hc.seal == Seal::Red ? 1 : 0);
            for (int t = 0; t < heldTriggers; ++t) {
                if (hc.enhancement == Enhancement::Steel) {
                    multF *= 1.5;
                    mult = std::max<int64_t>(1, static_cast<int64_t>(std::llround(multF)));
                    sb.heldEvents.push_back(HeldTriggerEvent{hc.id, -1, 0, 3, 2, "X1.5"});
                }
                if (!jokers.empty()) {
                    std::vector<JokerTriggerEvent> hEvs;
                    applyJokerHeldCardHooks(jokers, hc, i, (i == lowestIdx), chips, mult, hEvs, disabledIdx);
                    for (const auto& ev : hEvs) {
                        if (ev.multDelta != 0) {
                            multF += static_cast<double>(ev.multDelta);
                        }
                        if (ev.multNum != ev.multDen && ev.multDen > 0) {
                            multF = std::max(1.0, multF * static_cast<double>(ev.multNum) / static_cast<double>(ev.multDen));
                        }
                        sb.heldEvents.push_back(HeldTriggerEvent{
                            hc.id, ev.jokerIndex, ev.multDelta, ev.multNum, ev.multDen, ev.label
                        });
                    }
                    mult = std::max<int64_t>(1, static_cast<int64_t>(std::llround(multF)));
                }
            }
        }
    }

    // 3. End-of-hand Joker hooks & Joker Editions in strict left-to-right order
    if (!jokers.empty()) {
        const size_t evStart = sb.jokerEvents.size();
        applyJokerHandHooks(jokers, sb.eval, static_cast<int>(playedCards.size()),
                            handsLeftAfterPlay, discardsLeft, chips, mult, sb.jokerEvents, jokerCtx);
        syncMultFromEvents(evStart);
    }

    // Plasma Deck: balance Chips and Mult to their average before multiplying
    if (jokerCtx && jokerCtx->balanceChipsMult) {
        const double avg = (static_cast<double>(chips) + multF) * 0.5;
        chips = static_cast<int64_t>(std::llround(avg));
        multF = avg;
    }

    sb.finalChips = chips;
    sb.finalMult = std::max<int64_t>(1, static_cast<int64_t>(std::llround(multF)));
    sb.totalScore = static_cast<int64_t>(std::llround(static_cast<double>(chips) * multF));
    return sb;
}

} // namespace balatro
