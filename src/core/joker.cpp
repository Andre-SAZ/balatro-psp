#include "joker.hpp"
#include "poker_hand.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numeric>

namespace balatro {

namespace {

bool hasPareidolia(const std::vector<JokerInstance>& jokers, int disabledIdx = -1) {
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        if (i == disabledIdx || jokers[i].isPerished()) continue;
        if (jokers[i].id == JokerId::J_Pareidolia) return true;
    }
    return false;
}

bool isCardFace(const Card& c, bool pareidolia) {
    if (c.enhancement == Enhancement::Stone) return false;
    return pareidolia || c.isFaceCard();
}

// Resolve Blueprint/Brainstorm chain to the effective Joker index (or -1 if none/cycle/disabled/perished)
int resolveCopiedJokerIndex(const std::vector<JokerInstance>& jokers, int idx, int disabledIdx = -1, int depth = 0) {
    if (depth > 4 || idx < 0 || idx >= static_cast<int>(jokers.size())) return -1;
    if (idx == disabledIdx || jokers[idx].isPerished()) return -1;
    const JokerId id = jokers[idx].id;
    if (id == JokerId::J_Blueprint) {
        if (idx + 1 < static_cast<int>(jokers.size())) {
            return resolveCopiedJokerIndex(jokers, idx + 1, disabledIdx, depth + 1);
        }
        return -1;
    }
    if (id == JokerId::J_Brainstorm) {
        if (!jokers.empty() && idx != 0) {
            return resolveCopiedJokerIndex(jokers, 0, disabledIdx, depth + 1);
        }
        return -1;
    }
    return idx;
}

bool hasSmeared(const std::vector<JokerInstance>& jokers, int disabledIdx = -1) {
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        if (i == disabledIdx || jokers[i].isPerished()) continue;
        if (jokers[i].id == JokerId::J_Smeared) return true;
    }
    return false;
}

bool cardMatchesSuit(const Card& c, Suit target, bool smeared = false) {
    if (c.enhancement == Enhancement::Stone) return false;
    if (c.enhancement == Enhancement::Wild) return true;
    if (c.suit == target) return true;
    if (smeared) {
        const bool cRed = (c.suit == Suit::Hearts || c.suit == Suit::Diamonds);
        const bool tRed = (target == Suit::Hearts || target == Suit::Diamonds);
        return cRed == tRed;
    }
    return false;
}

void setRationalXMult(int32_t hundredths, int& mNum, int& mDen) {
    if (hundredths <= 100) {
        mNum = 1;
        mDen = 1;
        return;
    }
    const int g = std::gcd(static_cast<int>(hundredths), 100);
    mNum = static_cast<int>(hundredths) / g;
    mDen = 100 / g;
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
            const double val = static_cast<double>(mNum) / static_cast<double>(mDen);
            if ((mNum * 10) % mDen == 0) {
                std::snprintf(buf, sizeof(buf), "X%.1f", val);
            } else {
                std::snprintf(buf, sizeof(buf), "X%.2f", val);
            }
            ev.label = buf;
        }
    } else if (dChips != 0) {
        ev.label = "+" + std::to_string(dChips);
    } else {
        ev.label = "+" + std::to_string(dMult);
    }
    out.push_back(std::move(ev));
}

void evalSingleHandJoker(int sourceIdx, int emitterIdx, const std::vector<JokerInstance>& jokers,
                         const HandEvaluation& eval, int playedCardCount,
                         int handsLeftAfterPlay, int discardsLeft,
                         int64_t& chips, int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents,
                         const JokerScoringContext* ctx, int depth = 0) {
    if (depth > 4) return;
    if (sourceIdx < 0 || sourceIdx >= static_cast<int>(jokers.size())) return;
    const int disabledIdx = ctx ? ctx->disabledJokerIndex : -1;

    const JokerInstance& j = jokers[sourceIdx];
    if (sourceIdx == disabledIdx || j.isPerished()) return;
    const JokerId id = j.id;

    // Blueprint copies Joker to its right; Brainstorm copies leftmost Joker (including live state!)
    if (id == JokerId::J_Blueprint) {
        if (sourceIdx + 1 < static_cast<int>(jokers.size())) {
            evalSingleHandJoker(sourceIdx + 1, emitterIdx, jokers, eval,
                                playedCardCount, handsLeftAfterPlay, discardsLeft,
                                chips, mult, outEvents, ctx, depth + 1);
        }
        return;
    }
    if (id == JokerId::J_Brainstorm) {
        if (!jokers.empty() && sourceIdx != 0) {
            evalSingleHandJoker(0, emitterIdx, jokers, eval,
                                playedCardCount, handsLeftAfterPlay, discardsLeft,
                                chips, mult, outEvents, ctx, depth + 1);
        }
        return;
    }

    int dChips = 0;
    int dMult = 0;
    int mNum = 1;
    int mDen = 1;

    switch (id) {
        // Per-card Jokers (handled in applyJokerCardHooks) & pure passive/economy Jokers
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
        case JokerId::J_ShootTheMoon:
        case JokerId::J_Baron:
        case JokerId::J_RaisedFist:
        case JokerId::J_Mime:
        case JokerId::J_Dusk:
        case JokerId::J_Hack:
        case JokerId::J_SockAndBuskin:
        case JokerId::J_HangingChad:
        case JokerId::J_Egg:
        case JokerId::J_Gift:
        case JokerId::J_Rocket:
        case JokerId::J_TurtleBean:
        case JokerId::J_Invisible:
        case JokerId::J_Selzer:
        case JokerId::J_DelayedGrat:
        case JokerId::J_Satellite:
        case JokerId::J_Cloud9:
        case JokerId::J_Golden:
        case JokerId::J_Marble:
        case JokerId::J_ReservedParking:
        case JokerId::J_Oops:
        case JokerId::J_Pareidolia:
        case JokerId::J_FourFingers:
        case JokerId::J_Shortcut:
        case JokerId::J_Smeared:
        case JokerId::J_Splash:
        case JokerId::J_Dna:
        case JokerId::J_Trading:
        case JokerId::J_RingMaster:
        case JokerId::J_Chaos:
        case JokerId::J_CreditCard:
        case JokerId::J_Astronomer:
        case JokerId::J_ToTheMoon:
        case JokerId::J_Burnt:
        case JokerId::J_Faceless:
        case JokerId::J_Mail:
        case JokerId::J_MidasMask:
        case JokerId::J_Ticket:
        case JokerId::J_Business:
        case JokerId::J_8Ball:
        case JokerId::J_Space:
        case JokerId::J_Superposition:
        case JokerId::J_TodoList:
        case JokerId::J_Vagabond:
        case JokerId::J_Cartomancer:
        case JokerId::J_RiffRaff:
        case JokerId::J_Certificate:
        case JokerId::J_MrBones:
        case JokerId::J_Luchador:
        case JokerId::J_Matador:
        case JokerId::J_Perkeo:
        case JokerId::J_Ancient:
        case JokerId::J_Juggler:
        case JokerId::J_Drunkard:
        case JokerId::J_Troubadour:
        case JokerId::J_Burglar:
        case JokerId::J_MerryAndy:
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

        // Scaling, decaying, and stateful Jokers
        case JokerId::J_Stencil: {
            const int maxSlots = ctx ? ctx->maxJokerSlots : 5;
            int nonStencils = 0;
            for (const auto& jj : jokers) {
                if (jj.id != JokerId::J_Stencil) ++nonStencils;
            }
            const int emptySlots = std::max(1, maxSlots - nonStencils);
            if (emptySlots > 1) { mNum = emptySlots; mDen = 1; }
            break;
        }
        case JokerId::J_Misprint:
            if (ctx && ctx->rng) {
                std::uniform_int_distribution<int> misDist(0, 23);
                dMult = misDist(*ctx->rng);
            } else {
                dMult = 12;
            }
            break;
        case JokerId::J_GrosMichel:     dMult = 15; break;
        case JokerId::J_Cavendish:      mNum = 3; mDen = 1; break;
        case JokerId::J_Popcorn:        dMult = std::max<int32_t>(0, j.bonusMult); break;
        case JokerId::J_IceCream:       dChips = std::max<int32_t>(0, j.bonusChips); break;
        case JokerId::J_GreenJoker:     dMult = std::max<int32_t>(0, j.bonusMult); break;
        case JokerId::J_Square:         dChips = std::max<int32_t>(0, j.bonusChips); break;
        case JokerId::J_Runner:         dChips = std::max<int32_t>(0, j.bonusChips); break;
        case JokerId::J_Trousers:       dMult = std::max<int32_t>(0, j.bonusMult); break;
        case JokerId::J_Wee:            dChips = std::max<int32_t>(0, j.bonusChips); break;
        case JokerId::J_RideTheBus:     dMult = std::max<int32_t>(0, j.bonusMult); break;
        case JokerId::J_Castle:         dChips = std::max<int32_t>(0, j.bonusChips); break;
        case JokerId::J_Flash:          dMult = std::max<int32_t>(0, j.bonusMult); break;
        case JokerId::J_RedCard:        dMult = std::max<int32_t>(0, j.bonusMult); break;
        case JokerId::J_Ceremonial:     dMult = std::max<int32_t>(0, j.bonusMult); break;
        case JokerId::J_Ramen:          setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Constellation:  setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Hologram:       setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Vampire:        setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Madness:        setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Campfire:       setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Obelisk:        setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Glass:          setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_LuckyCat:       setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_HitTheRoad:     setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Yorick:         setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_Caino:          setRationalXMult(j.xMultHundredths, mNum, mDen); break;
        case JokerId::J_LoyaltyCard:    if (j.counter == 0) { mNum = 4; mDen = 1; } break;

        // Run-context dynamic scaling Jokers
        case JokerId::J_BlueJoker:      if (ctx) dChips = std::max(0, ctx->remainingDeckCards) * 2; break;
        case JokerId::J_Supernova:      if (ctx) dMult = std::max(0, ctx->handTimesPlayed); break;
        case JokerId::J_CardSharp:      if (ctx && ctx->handPlayedThisRound) { mNum = 3; mDen = 1; } break;
        case JokerId::J_FortuneTeller:  if (ctx) dMult = std::max(0, ctx->tarotsUsedThisRun); break;
        case JokerId::J_Throwback:      if (ctx && ctx->blindsSkippedThisRun > 0) setRationalXMult(100 + 25 * ctx->blindsSkippedThisRun, mNum, mDen); break;
        case JokerId::J_SteelJoker:     if (ctx && ctx->steelCardsInDeck > 0) setRationalXMult(100 + 20 * ctx->steelCardsInDeck, mNum, mDen); break;
        case JokerId::J_Stone:          if (ctx) dChips = std::max(0, ctx->stoneCardsInDeck) * 25; break;
        case JokerId::J_DriversLicense: if (ctx && ctx->enhancedCardsInDeck >= 16) { mNum = 3; mDen = 1; } break;
        case JokerId::J_Bull:           if (ctx) dChips = std::max(0, ctx->money) * 2; break;
        case JokerId::J_Bootstraps:     if (ctx) dMult = (std::max(0, ctx->money) / 5) * 2; break;
        case JokerId::J_Erosion:        if (ctx && ctx->fullDeckSize < 52) dMult = (52 - ctx->fullDeckSize) * 4; break;

        case JokerId::J_Stuntman:       dChips = 250; break;
        case JokerId::J_Blackboard: {
            bool allBlack = true;
            if (ctx && ctx->heldCards) {
                for (const Card& hc : *ctx->heldCards) {
                    if (hc.enhancement == Enhancement::Stone) {
                        allBlack = false;
                        break;
                    }
                    if (hc.enhancement == Enhancement::Wild) continue;
                    if (hc.suit != Suit::Spades && hc.suit != Suit::Clubs) {
                        allBlack = false;
                        break;
                    }
                }
            }
            if (allBlack) { mNum = 3; mDen = 1; }
            break;
        }
        case JokerId::J_FlowerPot: {
            if (ctx && ctx->playedCards) {
                const bool smeared = hasSmeared(jokers, disabledIdx);
                bool hasH = false, hasD = false, hasC = false, hasS = false;
                int wilds = 0;
                for (int idx : eval.scoringIndices) {
                    if (idx < 0 || idx >= static_cast<int>(ctx->playedCards->size())) continue;
                    const Card& c = (*ctx->playedCards)[idx];
                    if (c.debuffed || c.enhancement == Enhancement::Stone) continue;
                    if (c.enhancement == Enhancement::Wild) { ++wilds; continue; }
                    if (smeared) {
                        if (c.suit == Suit::Hearts || c.suit == Suit::Diamonds) {
                            if (!hasH) hasH = true;
                            else hasD = true;
                        } else {
                            if (!hasS) hasS = true;
                            else hasC = true;
                        }
                    } else {
                        if (c.suit == Suit::Hearts) hasH = true;
                        else if (c.suit == Suit::Diamonds) hasD = true;
                        else if (c.suit == Suit::Clubs) hasC = true;
                        else if (c.suit == Suit::Spades) hasS = true;
                    }
                }
                const int missing = (!hasH ? 1 : 0) + (!hasD ? 1 : 0) + (!hasC ? 1 : 0) + (!hasS ? 1 : 0);
                if (wilds >= missing) { mNum = 3; mDen = 1; }
            }
            break;
        }
        case JokerId::J_SeeingDouble: {
            if (ctx && ctx->playedCards) {
                const bool smeared = hasSmeared(jokers, disabledIdx);
                int totalValid = 0;
                int clubCapable = 0;
                int otherCapable = 0;
                int wildCount = 0;
                for (int idx : eval.scoringIndices) {
                    if (idx < 0 || idx >= static_cast<int>(ctx->playedCards->size())) continue;
                    const Card& c = (*ctx->playedCards)[idx];
                    if (c.debuffed || c.enhancement == Enhancement::Stone) continue;
                    if (c.enhancement == Enhancement::Wild) { ++wildCount; continue; }
                    ++totalValid;
                    const bool canBeClub = cardMatchesSuit(c, Suit::Clubs, smeared);
                    const bool canBeOther = smeared ? true : (c.suit != Suit::Clubs);
                    if (canBeClub) ++clubCapable;
                    if (canBeOther) ++otherCapable;
                }
                const bool ok = (totalValid + wildCount >= 2) &&
                                (clubCapable + wildCount >= 1) &&
                                (otherCapable + wildCount >= 1);
                if (ok) { mNum = 2; mDen = 1; }
            }
            break;
        }
        case JokerId::J_Swashbuckler: {
            int sellSum = 0;
            for (int idx = 0; idx < static_cast<int>(jokers.size()); ++idx) {
                if (idx != sourceIdx) sellSum += jokers[idx].sellValue();
            }
            dMult = sellSum;
            break;
        }
        case JokerId::J_Baseball: {
            for (int uIdx = 0; uIdx < static_cast<int>(jokers.size()); ++uIdx) {
                if (uIdx == disabledIdx) continue;
                const auto& jj = jokers[uIdx];
                if (!jj.isPerished() && jj.def().rarity == 2) {
                    pushEvent(outEvents, uIdx, -1, 0, 0, 3, 2, chips, mult);
                }
            }
            return;
        }
        case JokerId::J_Chicot:
        case JokerId::J_SixthSense:
        case JokerId::J_Seance:
        case JokerId::J_Hallucination:
        case JokerId::J_DietCola:
        case JokerId::J_Idol:
        default:
            // All 150 Jokers have explicit scoring, held-in-hand, retrigger, or passive/utility hooks
            break;
    }

    pushEvent(outEvents, emitterIdx, -1, dChips, dMult, mNum, mDen, chips, mult);
}

} // namespace

const JokerDef& getJokerDef(JokerId id) {
    const size_t idx = static_cast<size_t>(id);
    return kJokerDefs[idx < kJokerDefs.size() ? idx : 0];
}

int totalJokerCount() {
    return static_cast<int>(kJokerDefs.size());
}

int editionExtraCost(Edition edition) {
    switch (edition) {
        case Edition::Foil:        return 2;
        case Edition::Holographic: return 3;
        case Edition::Polychrome:  return 5;
        case Edition::Negative:    return 5;
        case Edition::Base:        return 0;
    }
    return 0;
}

JokerInstance::JokerInstance(JokerId id_, Edition edition_) : id(id_), edition(edition_) {
    switch (id_) {
        case JokerId::J_IceCream:    bonusChips = 100; break;
        case JokerId::J_Popcorn:     bonusMult = 20; break;
        case JokerId::J_Ramen:       xMultHundredths = 200; break;
        case JokerId::J_LoyaltyCard: counter = 5; break;
        case JokerId::J_TurtleBean:  counter = 5; break;
        case JokerId::J_Rocket:      counter = 1; break;
        case JokerId::J_Yorick:      counter = 23; break;
        case JokerId::J_Selzer:      counter = 10; break;
        case JokerId::J_TodoList:    targetSuitOrRank = static_cast<int32_t>(HandType::Pair); break;
        default: break;
    }
}

const JokerDef& JokerInstance::def() const {
    return getJokerDef(id);
}

int JokerInstance::sellValue() const {
    return std::max(1, (def().cost + editionExtraCost(edition)) / 2) + extraSellValue;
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

int countPlayedCardRetriggers(const std::vector<JokerInstance>& jokers,
                              const Card& scoredCard,
                              bool isFirstScoringCard,
                              int handsLeftAfterPlay,
                              int disabledJokerIndex,
                              std::vector<int>* outRetriggerJokers) {
    const bool pareidolia = hasPareidolia(jokers, disabledJokerIndex);
    int retriggers = 0;
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        const int targetIdx = resolveCopiedJokerIndex(jokers, i, disabledJokerIndex);
        if (targetIdx < 0) continue;
        const JokerInstance& target = jokers[targetIdx];
        int add = 0;
        switch (target.id) {
            case JokerId::J_HangingChad:
                if (isFirstScoringCard) add = 2;
                break;
            case JokerId::J_SockAndBuskin:
                if (isCardFace(scoredCard, pareidolia)) add = 1;
                break;
            case JokerId::J_Hack:
                if (scoredCard.enhancement != Enhancement::Stone &&
                    (scoredCard.rank == Rank::Two || scoredCard.rank == Rank::Three ||
                     scoredCard.rank == Rank::Four || scoredCard.rank == Rank::Five)) {
                    add = 1;
                }
                break;
            case JokerId::J_Dusk:
                if (handsLeftAfterPlay == 0) add = 1;
                break;
            case JokerId::J_Selzer:
                if (target.counter > 0) add = 1;
                break;
            default:
                break;
        }
        retriggers += add;
        if (outRetriggerJokers) {
            for (int r = 0; r < add; ++r) outRetriggerJokers->push_back(i);
        }
    }
    return retriggers;
}

int countHeldCardRetriggers(const std::vector<JokerInstance>& jokers, int disabledJokerIndex) {
    int retriggers = 0;
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        const int targetIdx = resolveCopiedJokerIndex(jokers, i, disabledJokerIndex);
        if (targetIdx >= 0 && jokers[targetIdx].id == JokerId::J_Mime) {
            retriggers += 1;
        }
    }
    return retriggers;
}

void applyJokerCardHooks(const std::vector<JokerInstance>& jokers,
                         const Card& scoredCard,
                         int scoredCardIdx,
                         int64_t& chips,
                         int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents,
                         bool isFirstFaceCard,
                         const JokerScoringContext* ctx) {
    const int disabledIdx = ctx ? ctx->disabledJokerIndex : -1;
    const bool pareidolia = hasPareidolia(jokers, disabledIdx);
    const bool smeared = hasSmeared(jokers, disabledIdx);
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        const int targetIdx = resolveCopiedJokerIndex(jokers, i, disabledIdx);
        if (targetIdx < 0) continue;
        const JokerInstance& target = jokers[targetIdx];
        const JokerId id = target.id;
        int dChips = 0;
        int dMult = 0;
        int mNum = 1;
        int mDen = 1;
        int dMoney = 0;

        switch (id) {
            case JokerId::GreedyJoker:
                if (cardMatchesSuit(scoredCard, Suit::Diamonds, smeared)) dMult = 3;
                break;
            case JokerId::LustyJoker:
                if (cardMatchesSuit(scoredCard, Suit::Hearts, smeared)) dMult = 3;
                break;
            case JokerId::WrathfulJoker:
                if (cardMatchesSuit(scoredCard, Suit::Spades, smeared)) dMult = 3;
                break;
            case JokerId::GluttonousJoker:
                if (cardMatchesSuit(scoredCard, Suit::Clubs, smeared)) dMult = 3;
                break;
            case JokerId::J_OnyxAgate:
                if (cardMatchesSuit(scoredCard, Suit::Clubs, smeared)) dMult = 7;
                break;
            case JokerId::J_Bloodstone:
                if (cardMatchesSuit(scoredCard, Suit::Hearts, smeared)) {
                    if (ctx && ctx->rng) {
                        std::uniform_int_distribution<int> coin(1, 2);
                        if (coin(*ctx->rng) <= ctx->probMult) {
                            mNum = 3; mDen = 2;
                        }
                    }
                }
                break;
            case JokerId::J_Arrowhead:
                if (cardMatchesSuit(scoredCard, Suit::Spades, smeared)) dChips = 50;
                break;
            case JokerId::J_RoughGem:
                if (cardMatchesSuit(scoredCard, Suit::Diamonds, smeared) && ctx && ctx->outMoneyEarned) {
                    *ctx->outMoneyEarned += 1;
                    dMoney = 1;
                }
                break;
            case JokerId::J_Ticket:
                if (scoredCard.enhancement == Enhancement::Gold && ctx && ctx->outMoneyEarned) {
                    *ctx->outMoneyEarned += 4;
                    dMoney = 4;
                }
                break;
            case JokerId::J_Business:
                if (isCardFace(scoredCard, pareidolia) && ctx && ctx->rng && ctx->outMoneyEarned) {
                    std::uniform_int_distribution<int> coin(1, 2);
                    if (coin(*ctx->rng) <= ctx->probMult) {
                        *ctx->outMoneyEarned += 2;
                        dMoney = 2;
                    }
                }
                break;
            case JokerId::J_Ancient: {
                const Suit targetSuit = static_cast<Suit>(
                    target.targetSuitOrRank >= 0 && target.targetSuitOrRank < 4 ? target.targetSuitOrRank : 0);
                if (cardMatchesSuit(scoredCard, targetSuit, smeared)) {
                    mNum = 3; mDen = 2;
                }
                break;
            }
            case JokerId::J_Idol: {
                const int code = (target.targetSuitOrRank >= 0 && target.targetSuitOrRank < 52)
                                     ? target.targetSuitOrRank : 0;
                const Suit targetSuit = static_cast<Suit>(code / 13);
                const Rank targetRank = static_cast<Rank>(code % 13);
                if (scoredCard.enhancement != Enhancement::Stone &&
                    scoredCard.rank == targetRank &&
                    cardMatchesSuit(scoredCard, targetSuit, smeared)) {
                    mNum = 2; mDen = 1;
                }
                break;
            }
            case JokerId::ScaryFace:
                if (isCardFace(scoredCard, pareidolia)) dChips = 30;
                break;
            case JokerId::J_Smiley:
                if (isCardFace(scoredCard, pareidolia)) dMult = 5;
                break;
            case JokerId::J_Photograph:
                if (isFirstFaceCard && isCardFace(scoredCard, pareidolia)) { mNum = 2; mDen = 1; }
                break;
            case JokerId::J_Triboulet:
                if (scoredCard.enhancement != Enhancement::Stone &&
                    (scoredCard.rank == Rank::King || scoredCard.rank == Rank::Queen)) {
                    mNum = 2; mDen = 1;
                }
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
            default:
                break;
        }

        if (dMoney > 0) {
            JokerTriggerEvent mev{};
            mev.jokerIndex = i;
            mev.cardIndex = scoredCardIdx;
            mev.moneyDelta = dMoney;
            mev.isGold = true;
            mev.label = "+$" + std::to_string(dMoney);
            outEvents.push_back(std::move(mev));
        }

        // Emit separate blue (+Chips) and red (+Mult) popups for dual-stat Jokers (Walkie Talkie, Scholar)
        if (dChips != 0 && dMult != 0 && mNum == mDen) {
            pushEvent(outEvents, i, scoredCardIdx, dChips, 0, 1, 1, chips, mult);
            pushEvent(outEvents, i, scoredCardIdx, 0, dMult, 1, 1, chips, mult);
        } else {
            pushEvent(outEvents, i, scoredCardIdx, dChips, dMult, mNum, mDen, chips, mult);
        }
    }
}

void applyJokerHeldCardHooks(const std::vector<JokerInstance>& jokers,
                             const Card& heldCard,
                             int heldCardIdx,
                             bool isLowestHeldCard,
                             int64_t& chips,
                             int64_t& mult,
                             std::vector<JokerTriggerEvent>& outEvents,
                             int disabledJokerIndex) {
    if (heldCard.debuffed) return;

    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        const int targetIdx = resolveCopiedJokerIndex(jokers, i, disabledJokerIndex);
        if (targetIdx < 0) continue;
        const JokerId id = jokers[targetIdx].id;
        int dChips = 0;
        int dMult = 0;
        int mNum = 1;
        int mDen = 1;

        switch (id) {
            case JokerId::J_Baron:
                if (heldCard.enhancement != Enhancement::Stone && heldCard.rank == Rank::King) {
                    mNum = 3; mDen = 2;
                }
                break;
            case JokerId::J_ShootTheMoon:
                if (heldCard.enhancement != Enhancement::Stone && heldCard.rank == Rank::Queen) {
                    dMult = 13;
                }
                break;
            case JokerId::J_RaisedFist:
                if (isLowestHeldCard && heldCard.enhancement != Enhancement::Stone) {
                    dMult = heldCard.baseChips() * 2;
                }
                break;
            default:
                break;
        }

        pushEvent(outEvents, i, heldCardIdx, dChips, dMult, mNum, mDen, chips, mult);
    }
}

void applyJokerHandHooks(const std::vector<JokerInstance>& jokers,
                         const HandEvaluation& eval,
                         int playedCardCount,
                         int handsLeftAfterPlay,
                         int discardsLeft,
                         int64_t& chips,
                         int64_t& mult,
                         std::vector<JokerTriggerEvent>& outEvents,
                         const JokerScoringContext* ctx) {
    const int disabledIdx = ctx ? ctx->disabledJokerIndex : -1;
    for (int i = 0; i < static_cast<int>(jokers.size()); ++i) {
        if (i == disabledIdx || jokers[i].isPerished()) continue;
        const Edition ed = jokers[i].edition;
        // Foil & Holographic editions trigger before/alongside the Joker's own effect
        if (ed == Edition::Foil) {
            pushEvent(outEvents, i, -1, 50, 0, 1, 1, chips, mult);
        } else if (ed == Edition::Holographic) {
            pushEvent(outEvents, i, -1, 0, 10, 1, 1, chips, mult);
        }

        evalSingleHandJoker(i, i, jokers, eval, playedCardCount,
                            handsLeftAfterPlay, discardsLeft, chips, mult, outEvents, ctx);

        // Polychrome triggers X1.5 Mult after the Joker's own effect
        if (ed == Edition::Polychrome) {
            pushEvent(outEvents, i, -1, 0, 0, 3, 2, chips, mult);
        }
    }
}

} // namespace balatro
