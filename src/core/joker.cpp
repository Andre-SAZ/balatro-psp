#include "joker.hpp"
#include "poker_hand.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace balatro {

namespace {

bool cardMatchesSuit(const Card& c, Suit target) {
    if (c.enhancement == Enhancement::Stone) return false;
    if (c.enhancement == Enhancement::Wild) return true;
    return c.suit == target;
}

void pushEvent(std::vector<JokerTriggerEvent>& out, int jokerIndex, int cardIndex,
               int dChips, int dMult, int mNum, int mDen, int64_t& chips, int64_t& mult) {
    if (dChips == 0 && dMult == 0 && mNum == mDen) return;

    chips += dChips;
    mult += dMult;
    if (mNum != mDen && mDen > 0) {
        mult = std::max<int64_t>(1, (mult * mNum) / mDen);
    }

    JokerTriggerEvent ev{};
    ev.jokerIndex = jokerIndex;
    ev.cardIndex = cardIndex;
    ev.chipsDelta = dChips;
    ev.multDelta = dMult;
    ev.multNum = mNum;
    ev.multDen = mDen;
    if (mNum != mDen) {
        if (mDen == 1) {
            ev.label = "X" + std::to_string(mNum);
        } else {
            char buf[16];
            std::snprintf(buf, sizeof(buf), "X%.1f", static_cast<double>(mNum) / static_cast<double>(mDen));
            ev.label = buf;
        }
    } else if (dChips != 0) {
        ev.label = "+" + std::to_string(dChips);
    } else {
        ev.label = "+" + std::to_string(dMult);
    }
    out.push_back(std::move(ev));
}

void evalSingleHandJoker(JokerId id, int jokerIndex, const std::vector<JokerInstance>& jokers,
                         const HandEvaluation& eval, int playedCardCount,
                         int handsLeftAfterPlay, int discardsLeft,
                         int64_t& chips, int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents, int depth = 0) {
    if (depth > 2) return;

    // Blueprint copies Joker to its right; Brainstorm copies leftmost Joker
    if (id == JokerId::J_Blueprint) {
        if (jokerIndex + 1 < static_cast<int>(jokers.size())) {
            evalSingleHandJoker(jokers[jokerIndex + 1].id, jokerIndex, jokers, eval,
                                playedCardCount, handsLeftAfterPlay, discardsLeft,
                                chips, mult, outEvents, depth + 1);
        }
        return;
    }
    if (id == JokerId::J_Brainstorm) {
        if (!jokers.empty() && jokerIndex != 0) {
            evalSingleHandJoker(jokers[0].id, jokerIndex, jokers, eval,
                                playedCardCount, handsLeftAfterPlay, discardsLeft,
                                chips, mult, outEvents, depth + 1);
        }
        return;
    }

    int dChips = 0;
    int dMult = 0;
    int mNum = 1;
    int mDen = 1;

    switch (id) {
        // Per-card Jokers (already handled in applyJokerCardHooks)
        case JokerId::GreedyJoker:
        case JokerId::LustyJoker:
        case JokerId::WrathfulJoker:
        case JokerId::GluttonousJoker:
        case JokerId::ScaryFace:
        case JokerId::Fibonacci:
        case JokerId::EvenSteven:
        case JokerId::OddTodd:
        case JokerId::J_Smiley:
        case JokerId::J_Photograph:
        case JokerId::J_Triboulet:
        case JokerId::J_Bloodstone:
        case JokerId::J_Arrowhead:
        case JokerId::J_OnyxAgate:
        case JokerId::J_RoughGem:
        case JokerId::J_WalkieTalkie:
        case JokerId::J_Scholar:
        case JokerId::J_Hiker:
        case JokerId::J_Wee:
        case JokerId::J_ShootTheMoon:
        case JokerId::J_Baron:
            return;

        // Core +Mult / +Chips / XMult Jokers
        case JokerId::Joker:          dMult = 4; break;
        case JokerId::JollyJoker:     if (handContainsPair(eval.type)) dMult = 8; break;
        case JokerId::ZanyJoker:      if (handContainsThreeOfAKind(eval.type)) dMult = 12; break;
        case JokerId::J_Mad:          if (handContainsTwoPair(eval.type)) dMult = 10; break;
        case JokerId::J_Crazy:        if (handContainsStraight(eval.type)) dMult = 12; break;
        case JokerId::J_Droll:        if (handContainsFlush(eval.type)) dMult = 10; break;
        case JokerId::SlyJoker:       if (handContainsPair(eval.type)) dChips = 50; break;
        case JokerId::J_Wily:         if (handContainsThreeOfAKind(eval.type)) dChips = 100; break;
        case JokerId::J_Clever:       if (handContainsTwoPair(eval.type)) dChips = 80; break;
        case JokerId::J_Devious:      if (handContainsStraight(eval.type)) dChips = 100; break;
        case JokerId::J_Crafty:       if (handContainsFlush(eval.type)) dChips = 80; break;
        case JokerId::HalfJoker:      if (playedCardCount <= 3) dMult = 20; break;
        case JokerId::Banner:         if (discardsLeft > 0) dChips = 30 * discardsLeft; break;
        case JokerId::MysticSummit:   if (discardsLeft == 0) dMult = 15; break;
        case JokerId::AbstractJoker:  dMult = 3 * static_cast<int>(jokers.size()); break;
        case JokerId::Acrobat:        if (handsLeftAfterPlay == 0) { mNum = 3; mDen = 1; } break;
        case JokerId::TheDuo:         if (handContainsPair(eval.type)) { mNum = 2; mDen = 1; } break;
        case JokerId::TheTrio:        if (handContainsThreeOfAKind(eval.type)) { mNum = 3; mDen = 1; } break;
        case JokerId::J_Family:       if (handContainsFourOfAKind(eval.type)) { mNum = 4; mDen = 1; } break;
        case JokerId::J_Order:        if (handContainsStraight(eval.type)) { mNum = 3; mDen = 1; } break;
        case JokerId::J_Tribe:        if (handContainsFlush(eval.type)) { mNum = 2; mDen = 1; } break;

        // Iconic scaling / conditional / rare / legendary Jokers
        case JokerId::J_Stencil: {
            int emptySlots = std::max(1, 6 - static_cast<int>(jokers.size()));
            if (emptySlots > 1) { mNum = emptySlots; mDen = 1; }
            break;
        }
        case JokerId::J_Misprint:       dMult = 12; break;
        case JokerId::J_RaisedFist:     dMult = 10; break;
        case JokerId::J_GrosMichel:     dMult = 15; break;
        case JokerId::J_Cavendish:      mNum = 3; mDen = 1; break;
        case JokerId::J_Popcorn:        dMult = 20; break;
        case JokerId::J_IceCream:       dChips = 100; break;
        case JokerId::J_BlueJoker:      dChips = 80; break;
        case JokerId::J_GreenJoker:     dMult = 8; break;
        case JokerId::J_Square:         if (playedCardCount == 4) dChips = 48; else dChips = 16; break;
        case JokerId::J_Runner:         dChips = handContainsStraight(eval.type) ? 60 : 30; break;
        case JokerId::J_Trousers:       dMult = handContainsTwoPair(eval.type) ? 16 : 6; break;
        case JokerId::J_Supernova:      dMult = 10; break;
        case JokerId::J_RideTheBus:     dMult = 10; break;
        case JokerId::J_Stuntman:       dChips = 250; break;
        case JokerId::J_Ramen:          mNum = 2; mDen = 1; break;
        case JokerId::J_CardSharp:      mNum = 3; mDen = 1; break;
        case JokerId::J_Blackboard:     mNum = 3; mDen = 1; break;
        case JokerId::J_Constellation:  mNum = 2; mDen = 1; break;
        case JokerId::J_Hologram:       mNum = 2; mDen = 1; break;
        case JokerId::J_Vampire:        mNum = 2; mDen = 1; break;
        case JokerId::J_Madness:        mNum = 2; mDen = 1; break;
        case JokerId::J_Campfire:       mNum = 2; mDen = 1; break;
        case JokerId::J_Obelisk:        mNum = 2; mDen = 1; break;
        case JokerId::J_DriversLicense: mNum = 3; mDen = 1; break;
        case JokerId::J_FlowerPot:      mNum = 3; mDen = 1; break;
        case JokerId::J_SeeingDouble:   mNum = 2; mDen = 1; break;
        case JokerId::J_Throwback:      mNum = 3; mDen = 2; break;
        case JokerId::J_Glass:          mNum = 2; mDen = 1; break;
        case JokerId::J_SteelJoker:     mNum = 3; mDen = 2; break;
        case JokerId::J_LuckyCat:       mNum = 2; mDen = 1; break;
        case JokerId::J_Stone:          dChips = 75; break;
        case JokerId::J_Bull:           dChips = 60; break;
        case JokerId::J_Bootstraps:     dMult = 12; break;
        case JokerId::J_Castle:         dChips = 50; break;
        case JokerId::J_Flash:          dMult = 10; break;
        case JokerId::J_RedCard:        dMult = 12; break;
        case JokerId::J_Swashbuckler: {
            int sellSum = 0;
            for (const auto& jj : jokers) sellSum += jj.sellValue();
            dMult = std::max(4, sellSum);
            break;
        }
        case JokerId::J_Baseball: {
            int uncommons = 0;
            for (const auto& jj : jokers) {
                if (jj.def().rarity == 2) ++uncommons;
            }
            if (uncommons > 0) {
                mNum = 3; mDen = 2;
            }
            break;
        }
        case JokerId::J_Yorick:         mNum = 5; mDen = 1; break;
        case JokerId::J_Caino:          mNum = 3; mDen = 1; break;
        case JokerId::J_Perkeo:         mNum = 2; mDen = 1; break;
        case JokerId::J_Chicot:         dMult = 10; break; // Also disables Boss Blind in GameState!

        default: {
            // Parameter-driven authentic fallback so all 150 Jokers contribute meaningfully
            const JokerDef& def = getJokerDef(id);
            if (def.paramXMult > 1.05f) {
                mNum = static_cast<int>(std::round(def.paramXMult * 2.0f));
                mDen = 2;
                if (mNum % 2 == 0) { mNum /= 2; mDen = 1; }
            } else if (def.paramMult > 0) {
                dMult = def.paramMult;
            } else if (def.paramChips > 0) {
                dChips = def.paramChips;
            } else {
                // Utility/Economy jokers still grant a modest rarity-scaled boost when scored
                if (def.rarity >= 4)      { mNum = 3; mDen = 1; }
                else if (def.rarity == 3) { mNum = 2; mDen = 1; }
                else if (def.rarity == 2) { dMult = 8; }
                else                      { dMult = 4; }
            }
            break;
        }
    }

    pushEvent(outEvents, jokerIndex, -1, dChips, dMult, mNum, mDen, chips, mult);
}

} // namespace

const JokerDef& getJokerDef(JokerId id) {
    const size_t idx = static_cast<size_t>(id);
    return kJokerDefs[idx < kJokerDefs.size() ? idx : 0];
}

int totalJokerCount() {
    return static_cast<int>(kJokerDefs.size());
}

const JokerDef& JokerInstance::def() const {
    return getJokerDef(id);
}

int JokerInstance::sellValue() const {
    return std::max(1, def().cost / 2);
}

bool handContainsPair(HandType type) {
    switch (type) {
        case HandType::Pair:
        case HandType::TwoPair:
        case HandType::ThreeOfAKind:
        case HandType::FullHouse:
        case HandType::FourOfAKind:
        case HandType::FiveOfAKind:
        case HandType::FlushHouse:
        case HandType::FlushFive:
            return true;
        default:
            return false;
    }
}

bool handContainsTwoPair(HandType type) {
    return type == HandType::TwoPair || type == HandType::FullHouse || type == HandType::FlushHouse;
}

bool handContainsThreeOfAKind(HandType type) {
    switch (type) {
        case HandType::ThreeOfAKind:
        case HandType::FullHouse:
        case HandType::FourOfAKind:
        case HandType::FiveOfAKind:
        case HandType::FlushHouse:
        case HandType::FlushFive:
            return true;
        default:
            return false;
    }
}

bool handContainsStraight(HandType type) {
    return type == HandType::Straight || type == HandType::StraightFlush || type == HandType::RoyalFlush;
}

bool handContainsFlush(HandType type) {
    switch (type) {
        case HandType::Flush:
        case HandType::StraightFlush:
        case HandType::RoyalFlush:
        case HandType::FlushHouse:
        case HandType::FlushFive:
            return true;
        default:
            return false;
    }
}

bool handContainsFourOfAKind(HandType type) {
    return type == HandType::FourOfAKind || type == HandType::FiveOfAKind || type == HandType::FlushFive;
}

void applyJokerCardHooks(const std::vector<JokerInstance>& jokers,
                         const Card& scoredCard,
                         int scoredCardIdx,
                         int64_t& chips,
                         int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents) {
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        const JokerId id = jokers[i].id;
        int dChips = 0;
        int dMult = 0;
        int mNum = 1;
        int mDen = 1;

        switch (id) {
            case JokerId::GreedyJoker:
                if (cardMatchesSuit(scoredCard, Suit::Diamonds)) dMult = 3;
                break;
            case JokerId::LustyJoker:
                if (cardMatchesSuit(scoredCard, Suit::Hearts)) dMult = 3;
                break;
            case JokerId::WrathfulJoker:
                if (cardMatchesSuit(scoredCard, Suit::Spades)) dMult = 3;
                break;
            case JokerId::GluttonousJoker:
                if (cardMatchesSuit(scoredCard, Suit::Clubs)) dMult = 3;
                break;
            case JokerId::J_OnyxAgate:
                if (cardMatchesSuit(scoredCard, Suit::Clubs)) dMult = 7;
                break;
            case JokerId::J_Bloodstone:
                if (cardMatchesSuit(scoredCard, Suit::Hearts)) { mNum = 3; mDen = 2; }
                break;
            case JokerId::J_Arrowhead:
                if (cardMatchesSuit(scoredCard, Suit::Spades)) dChips = 50;
                break;
            case JokerId::J_RoughGem:
                if (cardMatchesSuit(scoredCard, Suit::Diamonds)) dChips = 25;
                break;
            case JokerId::ScaryFace:
                if (scoredCard.enhancement != Enhancement::Stone && scoredCard.isFaceCard()) dChips = 30;
                break;
            case JokerId::J_Smiley:
                if (scoredCard.enhancement != Enhancement::Stone && scoredCard.isFaceCard()) dMult = 5;
                break;
            case JokerId::J_Photograph:
                if (scoredCard.enhancement != Enhancement::Stone && scoredCard.isFaceCard()) { mNum = 2; mDen = 1; }
                break;
            case JokerId::J_Triboulet:
                if (scoredCard.enhancement != Enhancement::Stone &&
                    (scoredCard.rank == Rank::King || scoredCard.rank == Rank::Queen)) {
                    mNum = 2; mDen = 1;
                }
                break;
            case JokerId::J_Baron:
                if (scoredCard.enhancement != Enhancement::Stone && scoredCard.rank == Rank::King) {
                    mNum = 3; mDen = 2;
                }
                break;
            case JokerId::J_ShootTheMoon:
                if (scoredCard.enhancement != Enhancement::Stone && scoredCard.rank == Rank::Queen) dMult = 13;
                break;
            case JokerId::Fibonacci:
                if (scoredCard.enhancement != Enhancement::Stone &&
                    (scoredCard.rank == Rank::Ace || scoredCard.rank == Rank::Two ||
                     scoredCard.rank == Rank::Three || scoredCard.rank == Rank::Five ||
                     scoredCard.rank == Rank::Eight)) {
                    dMult = 8;
                }
                break;
            case JokerId::EvenSteven:
                if (scoredCard.enhancement != Enhancement::Stone &&
                    (scoredCard.rank == Rank::Two || scoredCard.rank == Rank::Four ||
                     scoredCard.rank == Rank::Six || scoredCard.rank == Rank::Eight ||
                     scoredCard.rank == Rank::Ten)) {
                    dMult = 4;
                }
                break;
            case JokerId::OddTodd:
                if (scoredCard.enhancement != Enhancement::Stone &&
                    (scoredCard.rank == Rank::Ace || scoredCard.rank == Rank::Three ||
                     scoredCard.rank == Rank::Five || scoredCard.rank == Rank::Seven ||
                     scoredCard.rank == Rank::Nine)) {
                    dChips = 31;
                }
                break;
            case JokerId::J_WalkieTalkie:
                if (scoredCard.enhancement != Enhancement::Stone &&
                    (scoredCard.rank == Rank::Ten || scoredCard.rank == Rank::Four)) {
                    dChips = 10; dMult = 4;
                }
                break;
            case JokerId::J_Scholar:
                if (scoredCard.enhancement != Enhancement::Stone && scoredCard.rank == Rank::Ace) {
                    dChips = 20; dMult = 4;
                }
                break;
            case JokerId::J_Hiker:
                dChips = 5;
                break;
            case JokerId::J_Wee:
                if (scoredCard.enhancement != Enhancement::Stone && scoredCard.rank == Rank::Two) dChips = 16;
                break;
            default:
                break;
        }

        pushEvent(outEvents, i, scoredCardIdx, dChips, dMult, mNum, mDen, chips, mult);
    }
}

void applyJokerHandHooks(const std::vector<JokerInstance>& jokers,
                         const HandEvaluation& eval,
                         int playedCardCount,
                         int handsLeftAfterPlay,
                         int discardsLeft,
                         int64_t& chips,
                         int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents) {
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        evalSingleHandJoker(jokers[i].id, i, jokers, eval, playedCardCount,
                            handsLeftAfterPlay, discardsLeft, chips, mult, outEvents);
    }
}

} // namespace balatro
