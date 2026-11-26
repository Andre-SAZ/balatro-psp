#include "poker_hand.hpp"

#include <algorithm>
#include <array>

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

HandEvaluation evaluateHand(const std::vector<Card>& playedCards) {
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

    bool isFlush = false;
    if (activeIdx.size() >= 5) {
        for (int s = 0; s < 4; ++s) {
            int matchCount = 0;
            for (int idx : activeIdx) {
                if (playedCards[idx].enhancement == Enhancement::Wild ||
                    static_cast<int>(playedCards[idx].suit) == s) {
                    ++matchCount;
                }
            }
            if (matchCount >= 5) {
                isFlush = true;
                break;
            }
        }
    }

    bool isStraight = false;
    bool isRoyal = false;
    if (activeIdx.size() == 5 && groups.size() == 5) {
        std::array<int, 5> ranks{};
        for (int i = 0; i < 5; ++i) {
            ranks[i] = static_cast<int>(playedCards[activeIdx[i]].rank);
        }
        std::sort(ranks.begin(), ranks.end());

        if (ranks[4] - ranks[0] == 4) {
            isStraight = true;
            if (ranks[0] == static_cast<int>(Rank::Ten) && ranks[4] == static_cast<int>(Rank::Ace)) {
                isRoyal = true;
            }
        } else if (ranks[0] == 0 && ranks[1] == 1 && ranks[2] == 2 && ranks[3] == 3 && ranks[4] == 12) {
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
        result.scoringIndices = activeIdx;
    } else if (topCount == 4) {
        result.type = HandType::FourOfAKind;
        result.scoringIndices = byRank[groups[0].rank];
    } else if (topCount == 3 && secondCount == 2) {
        result.type = HandType::FullHouse;
        result.scoringIndices = activeIdx;
    } else if (isFlush) {
        result.type = HandType::Flush;
        result.scoringIndices = activeIdx;
    } else if (isStraight) {
        result.type = HandType::Straight;
        result.scoringIndices = activeIdx;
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
    appendStoneIndices(playedCards, result.scoringIndices);
    return result;
}

ScoreBreakdown calculateHandScore(const std::vector<Card>& playedCards,
                                  const HandLevelTable& levels,
                                  const std::vector<JokerInstance>& jokers,
                                  int handsLeftAfterPlay,
                                  int discardsLeft) {
    ScoreBreakdown sb{};
    sb.eval = evaluateHand(playedCards);
    if (sb.eval.type == HandType::None) {
        return sb;
    }

    const HandType levelKey = (sb.eval.type == HandType::RoyalFlush) ? HandType::StraightFlush : sb.eval.type;
    const HandLevel& hl = levels[static_cast<size_t>(levelKey)];

    sb.handLevel = hl.level;
    sb.baseChips = hl.chips();
    sb.baseMult = hl.mult();

    int64_t chips = sb.baseChips;
    int64_t mult = sb.baseMult;

    // 1. Score each card left-to-right + per-card Joker hooks
    for (int idx : sb.eval.scoringIndices) {
        const Card& c = playedCards[idx];
        if (c.debuffed) {
            continue;
        }
        chips += c.baseChips() + c.bonusChips;

        if (c.enhancement == Enhancement::Bonus) {
            chips += 30;
        } else if (c.enhancement == Enhancement::Mult) {
            mult += 4;
        } else if (c.enhancement == Enhancement::Glass) {
            mult *= 2;
        }

        if (c.edition == Edition::Foil) {
            chips += 50;
        } else if (c.edition == Edition::Holographic) {
            mult += 10;
        } else if (c.edition == Edition::Polychrome) {
            mult = (mult * 3) / 2;
        }

        if (!jokers.empty()) {
            applyJokerCardHooks(jokers, c, idx, chips, mult, sb.jokerEvents);
        }
    }

    // 2. End-of-hand Joker hooks in strict left-to-right order
    if (!jokers.empty()) {
        applyJokerHandHooks(jokers, sb.eval, static_cast<int>(playedCards.size()),
                            handsLeftAfterPlay, discardsLeft, chips, mult, sb.jokerEvents);
    }

    sb.finalChips = chips;
    sb.finalMult = mult;
    sb.totalScore = chips * mult;
    return sb;
}

} // namespace balatro
