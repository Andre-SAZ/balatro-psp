#include "game_state.hpp"

#include <algorithm>
#include <array>

namespace balatro {

namespace {
constexpr std::array<DeckDef, static_cast<size_t>(DeckType::Count)> kDeckDefs = {{
    {DeckType::Red,       "Red Deck",       "+1 discard every round",                                  0, 0},
    {DeckType::Blue,      "Blue Deck",      "+1 hand every round",                                     0, 2},
    {DeckType::Yellow,    "Yellow Deck",    "Start with extra $10",                                    1, 2},
    {DeckType::Green,     "Green Deck",     "+$2 per remaining Hand, +$1 per Discard, no interest",    2, 2},
    {DeckType::Black,     "Black Deck",     "+1 Joker slot, -1 hand every round",                      3, 2},
    {DeckType::Magic,     "Magic Deck",     "+1 consumable slot, start with 2x The Fool",              0, 3},
    {DeckType::Nebula,    "Nebula Deck",    "Shop Planets match top hand, -1 consumable slot",         3, 0},
    {DeckType::Ghost,     "Ghost Deck",     "2x Joker edition odds, start with Hex",                   6, 2},
    {DeckType::Abandoned, "Abandoned Deck", "Start run with no Face Cards in your deck",               3, 3},
    {DeckType::Checkered, "Checkered Deck", "Start run with 26 Spades and 26 Hearts in deck",          1, 3},
    {DeckType::Zodiac,    "Zodiac Deck",    "+1 Shop offer slot with extra Tarots & Planets",          3, 4},
    {DeckType::Painted,   "Painted Deck",   "+2 hand size, -1 Joker slot",                             4, 3},
    {DeckType::Anaglyph,  "Anaglyph Deck",  "After defeating each Boss Blind, gain a Double Tag",      2, 4},
    {DeckType::Plasma,    "Plasma Deck",    "Balance Chips and Mult; 2x base Blind size",              4, 2},
    {DeckType::Erratic,   "Erratic Deck",   "All Ranks and Suits in deck are randomized",              2, 3},
}};
} // namespace

const DeckDef& getDeckDef(DeckType type) {
    const size_t idx = static_cast<size_t>(type);
    return kDeckDefs[idx < kDeckDefs.size() ? idx : 0];
}

namespace {

bool isEternalCompatible(JokerId id) {
    switch (id) {
        case JokerId::J_Luchador:
        case JokerId::J_DietCola:
        case JokerId::J_Invisible:
        case JokerId::J_GrosMichel:
        case JokerId::J_Cavendish:
        case JokerId::J_IceCream:
        case JokerId::J_Popcorn:
        case JokerId::J_Ramen:
        case JokerId::J_TurtleBean:
        case JokerId::J_Selzer:
        case JokerId::J_MrBones:
            return false;
        default:
            return true;
    }
}

bool isPerishableCompatible(JokerId id) {
    switch (id) {
        case JokerId::J_GreenJoker:
        case JokerId::J_Square:
        case JokerId::J_Runner:
        case JokerId::J_Trousers:
        case JokerId::J_Wee:
        case JokerId::J_RideTheBus:
        case JokerId::J_Castle:
        case JokerId::J_Flash:
        case JokerId::J_RedCard:
        case JokerId::J_Ceremonial:
        case JokerId::J_Constellation:
        case JokerId::J_Hologram:
        case JokerId::J_Vampire:
        case JokerId::J_Madness:
        case JokerId::J_Campfire:
        case JokerId::J_Obelisk:
        case JokerId::J_Glass:
        case JokerId::J_LuckyCat:
        case JokerId::J_HitTheRoad:
        case JokerId::J_Yorick:
        case JokerId::J_Caino:
        case JokerId::J_Rocket:
        case JokerId::J_Egg:
            return false;
        default:
            return true;
    }
}

constexpr std::array<StakeDef, static_cast<size_t>(StakeId::Count)> kStakeDefs = {{
    {StakeId::White,  "White Stake",  "Base difficulty",                                    0, 0},
    {StakeId::Red,    "Red Stake",    "Small Blind gives no reward money",                  1, 0},
    {StakeId::Green,  "Green Stake",  "Required score scales faster for each Ante",         2, 0},
    {StakeId::Black,  "Black Stake",  "Shop can have Eternal Jokers (cannot sell/destroy)", 4, 0},
    {StakeId::Blue,   "Blue Stake",   "-1 Discard each round",                              3, 0},
    {StakeId::Purple, "Purple Stake", "Required score scales even faster for each Ante",    0, 1},
    {StakeId::Orange, "Orange Stake", "Shop can have Perishable Jokers (debuffed in 5 rds)",1, 1},
    {StakeId::Gold,   "Gold Stake",   "Shop can have Rental Jokers ($1 buy, -$3/round)",    2, 1},
}};

constexpr std::array<ChallengeDef, static_cast<size_t>(ChallengeId::Count)> kChallengeDefs = {{
    {ChallengeId::None,              "Standard Run",      "Normal run with selected Deck & Stake"},
    {ChallengeId::TheOmelette,       "The Omelette",      "Start with 5 Eggs; no Blind rewards or interest"},
    {ChallengeId::FifteenMinuteCity, "15 Minute City",    "Start with Eternal Ride the Bus & Shortcut"},
    {ChallengeId::RichGetRicher,     "Rich get Richer",   "Start with $100, Seed Money, Money Tree & Eternal Bull"},
    {ChallengeId::OnAKnifeEdge,      "On a Knife's Edge", "Start with Eternal Ceremonial Dagger & Green scaling"},
    {ChallengeId::XRayVision,        "X-Ray Vision",      "1 in 4 cards are drawn face down"},
    {ChallengeId::MadWorld,          "Mad World",         "Start with Eternal Madness, Pareidolia & Business Card"},
    {ChallengeId::LuxuryTax,         "Luxury Tax",        "Start with 10 hand size; -1 hand size per $5 held"},
    {ChallengeId::NonPerishable,     "Non-Perishable",    "All Shop Jokers are Eternal; start with $10"},
    {ChallengeId::Medusa,            "Medusa",            "All face cards start as Stone; Eternal Marble Joker"},
    {ChallengeId::DoubleOrNothing,   "Double or Nothing", "All cards have Red Seals, but debuff after being played"},
    {ChallengeId::Typecast,          "Typecast",          "After Ante 4 Boss, all Jokers become Eternal & 0 slots"},
    {ChallengeId::Inflation,         "Inflation",         "+$1 to all Shop prices per purchase; start with Credit Card"},
    {ChallengeId::BramPoker,         "Bram Poker",        "Eternal Vampire, Magic Trick/Illusion, Empress/Emperor; no Shop Jokers"},
    {ChallengeId::Fragile,           "Fragile",           "Entire 52-card deck starts as Glass cards"},
    {ChallengeId::Monolith,          "Monolith",          "Start with Eternal Marble Joker & Eternal Obelisk"},
    {ChallengeId::BlastOff,          "Blast Off",         "2 Hands, 2 Discards, 4 Joker slots, Eternal Constellation & Rocket"},
    {ChallengeId::FiveCardDraw,      "Five-Card Draw",    "5 Hand size, 6 Discards, 7 Joker slots, Card Sharp & Joker"},
    {ChallengeId::GoldenNeedle,      "Golden Needle",     "1 Hand, 6 Discards, $11, Credit Card; Discards cost $1"},
    {ChallengeId::Cruelty,           "Cruelty",           "Small & Big Blinds give $0 reward; only 3 Joker slots"},
    {ChallengeId::Jokerless,         "Jokerless",         "0 Joker slots and no Jokers in the Shop"},
}};

} // namespace

const StakeDef& getStakeDef(StakeId stake) {
    const size_t idx = static_cast<size_t>(stake);
    return kStakeDefs[idx < kStakeDefs.size() ? idx : 0];
}

const ChallengeDef& getChallengeDef(ChallengeId challenge) {
    const size_t idx = static_cast<size_t>(challenge);
    return kChallengeDefs[idx < kChallengeDefs.size() ? idx : 0];
}

GameState::GameState()
    : rng_(12345u),
      handLevels_(createDefaultHandLevels()),
      blindInfo_(createBlindInfo(1, BlindType::Small)) {}

void GameState::buildStandardDeck() {
    fullDeck_.clear();
    int nextId = 1;

    if (deckType_ == DeckType::Abandoned) {
        // 40-card deck: no Jack, Queen, King
        fullDeck_.reserve(40);
        for (int s = 0; s < 4; ++s) {
            for (int r = 0; r < 13; ++r) {
                const Rank rk = static_cast<Rank>(r);
                if (rk == Rank::Jack || rk == Rank::Queen || rk == Rank::King) continue;
                Card c{};
                c.id = nextId++;
                c.suit = static_cast<Suit>(s);
                c.rank = rk;
                fullDeck_.push_back(c);
            }
        }
    } else if (deckType_ == DeckType::Checkered) {
        // 52-card deck: 26 Spades + 26 Hearts
        fullDeck_.reserve(52);
        const Suit suits[4] = {Suit::Spades, Suit::Spades, Suit::Hearts, Suit::Hearts};
        for (int s = 0; s < 4; ++s) {
            for (int r = 0; r < 13; ++r) {
                Card c{};
                c.id = nextId++;
                c.suit = suits[s];
                c.rank = static_cast<Rank>(r);
                fullDeck_.push_back(c);
            }
        }
    } else if (deckType_ == DeckType::Erratic) {
        // 52-card deck: every rank and suit randomized
        fullDeck_.reserve(52);
        std::uniform_int_distribution<int> suitDist(0, 3);
        std::uniform_int_distribution<int> rankDist(0, 12);
        for (int i = 0; i < 52; ++i) {
            Card c{};
            c.id = nextId++;
            c.suit = static_cast<Suit>(suitDist(rng_));
            c.rank = static_cast<Rank>(rankDist(rng_));
            fullDeck_.push_back(c);
        }
    } else {
        fullDeck_.reserve(52);
        for (int s = 0; s < 4; ++s) {
            for (int r = 0; r < 13; ++r) {
                Card c{};
                c.id = nextId++;
                c.suit = static_cast<Suit>(s);
                c.rank = static_cast<Rank>(r);
                fullDeck_.push_back(c);
            }
        }
    }
    nextCardId_ = nextId;
}

uint32_t GameState::hashSeedText(const std::string& text) {
    uint32_t h = 2166136261u;
    for (unsigned char c : text) {
        if (c >= 'a' && c <= 'z') c = static_cast<unsigned char>(c - 'a' + 'A');
        h ^= c;
        h *= 16777619u;
    }
    return h == 0 ? 1u : h;
}

std::string GameState::formatSeedFromUint(uint32_t seed) {
    static constexpr const char kChars[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    std::string out(8, 'A');
    uint32_t x = seed ^ 0x9E3779B9u;
    for (int i = 0; i < 8; ++i) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        out[i] = kChars[x % 36u];
    }
    return out;
}

void GameState::continueEndless() {
    if (phase_ != GamePhase::Victory) return;
    endlessMode_ = true;
    enterShop();
}

void GameState::startNewRun(uint32_t seed, DeckType deck, bool goToBlindSelect,
                            StakeId stake, ChallengeId challenge,
                            const std::string& seedText) {
    seed_ = seed;
    isSeeded_ = !seedText.empty();
    seedText_ = seedText.empty() ? formatSeedFromUint(seed) : seedText;
    endlessMode_ = false;
    rng_.seed(seed);
    deckType_ = deck;
    stake_ = (challenge == ChallengeId::OnAKnifeEdge && static_cast<int>(stake) < static_cast<int>(StakeId::Green))
                 ? StakeId::Green : stake;
    challenge_ = challenge;
    handLevels_ = createDefaultHandLevels();
    jokers_.clear();
    consumables_.clear();
    consumableNegative_.clear();
    shopOffers_.clear();
    lastMessage_.clear();

    maxHands_ = 4;
    if (deck == DeckType::Blue) maxHands_ = 5;
    else if (deck == DeckType::Black) maxHands_ = 3;

    maxDiscards_ = (deck == DeckType::Red) ? 4 : 3;
    if (static_cast<int>(stake_) >= static_cast<int>(StakeId::Blue)) {
        maxDiscards_ = std::max(0, maxDiscards_ - 1);
    }
    handSize_ = (deck == DeckType::Painted) ? 10 : 8;
    money_ = (deck == DeckType::Yellow) ? 14 : 4;
    roundNumber_ = 1;
    rerollCost_ = 5;
    freeRerollsLeft_ = 0;
    handsPlayedThisRoundCount_ = 0;
    sortMode_ = SortMode::ByRank;
    grosMichelExtinct_ = false;
    tarotsUsedThisRun_ = 0;
    blindsSkippedThisRun_ = 0;
    discardsUsedThisRound_ = 0;
    uniquePlanetsUsedMask_ = 0;
    handsPlayedThisRoundMask_ = 0;
    hasLastUsedConsumable_ = false;
    lastUsedConsumable_ = ConsumableId::Pluto;
    usedBossMask_ = 0;
    mouthLockedHand_ = HandType::None;
    disabledJokerIndex_ = -1;
    forcedSelectedCardId_ = -1;
    verdantLeafCleared_ = false;
    bossDisabledByLuchador_ = false;
    roundBonusHandSize_ = 0;
    for (auto it = pendingTags_.begin(); it != pendingTags_.end();) {
        if (*it == SkipTagId::Juggle) {
            roundBonusHandSize_ += 3;
            it = pendingTags_.erase(it);
        } else {
            ++it;
        }
    }
    playedCardIdsThisAnte_.clear();
    ownedVouchersMask_ = 0;
    shopPacks_.clear();
    packChoices_.clear();
    pendingPackQueue_.clear();
    packPicksRemaining_ = 0;
    packReturnPhase_ = GamePhase::Shop;
    lastPickUsedConsumable_ = false;
    pendingTags_.clear();
    roundBonusHandSize_ = 0;
    bossDisabledByLuchador_ = false;
    skippedBlindsMask_ = 0;
    ante_ = 1;
    rollBossForCurrentAnte();
    rollVoucherForCurrentAnte();
    rollTagsForCurrentAnte();
    buildStandardDeck();

    if (deck == DeckType::Magic) {
        pushConsumable(ConsumableId::TheFool, false);
        pushConsumable(ConsumableId::TheFool, false);
    } else if (deck == DeckType::Ghost) {
        pushConsumable(ConsumableId::Hex, false);
    }

    // Apply Challenge starting rules
    inflationExtraCost_ = 0;
    auto addEternal = [&](JokerId jid) {
        JokerInstance ji{jid};
        ji.eternal = true;
        jokers_.push_back(ji);
    };
    switch (challenge_) {
        case ChallengeId::TheOmelette:
            for (int k = 0; k < 5; ++k) jokers_.push_back(JokerInstance{JokerId::J_Egg});
            break;
        case ChallengeId::FifteenMinuteCity:
            addEternal(JokerId::J_RideTheBus);
            addEternal(JokerId::J_Shortcut);
            break;
        case ChallengeId::RichGetRicher:
            money_ = 100;
            ownedVouchersMask_ |= (1u << static_cast<uint32_t>(VoucherId::SeedMoney));
            ownedVouchersMask_ |= (1u << static_cast<uint32_t>(VoucherId::MoneyTree));
            addEternal(JokerId::J_Bull);
            break;
        case ChallengeId::OnAKnifeEdge:
            addEternal(JokerId::J_Ceremonial);
            break;
        case ChallengeId::MadWorld:
            addEternal(JokerId::J_Madness);
            addEternal(JokerId::J_Pareidolia);
            addEternal(JokerId::J_Business);
            break;
        case ChallengeId::LuxuryTax:
            handSize_ = 10;
            break;
        case ChallengeId::NonPerishable:
            money_ = 10;
            break;
        case ChallengeId::Medusa:
            for (Card& c : fullDeck_) {
                if (c.isFaceCard()) c.enhancement = Enhancement::Stone;
            }
            addEternal(JokerId::J_Marble);
            break;
        case ChallengeId::DoubleOrNothing:
            for (Card& c : fullDeck_) c.seal = Seal::Red;
            break;
        case ChallengeId::Inflation:
            jokers_.push_back(JokerInstance{JokerId::J_CreditCard});
            break;
        case ChallengeId::BramPoker:
            addEternal(JokerId::J_Vampire);
            ownedVouchersMask_ |= (1u << static_cast<uint32_t>(VoucherId::Hone));
            ownedVouchersMask_ |= (1u << static_cast<uint32_t>(VoucherId::CrystalBall));
            pushConsumable(ConsumableId::TheEmpress, false);
            pushConsumable(ConsumableId::TheEmperor, false);
            break;
        case ChallengeId::Fragile:
            for (Card& c : fullDeck_) c.enhancement = Enhancement::Glass;
            break;
        case ChallengeId::Monolith:
            addEternal(JokerId::J_Marble);
            addEternal(JokerId::J_Obelisk);
            break;
        case ChallengeId::BlastOff:
            maxHands_ = 2;
            maxDiscards_ = 2;
            ownedVouchersMask_ |= (1u << static_cast<uint32_t>(VoucherId::Telescope));
            ownedVouchersMask_ |= (1u << static_cast<uint32_t>(VoucherId::Observatory));
            addEternal(JokerId::J_Constellation);
            addEternal(JokerId::J_Rocket);
            break;
        case ChallengeId::FiveCardDraw:
            handSize_ = 5;
            maxDiscards_ = 6;
            jokers_.push_back(JokerInstance{JokerId::J_CardSharp});
            jokers_.push_back(JokerInstance{JokerId::Joker});
            break;
        case ChallengeId::GoldenNeedle:
            maxHands_ = 1;
            maxDiscards_ = 6;
            money_ = 11;
            jokers_.push_back(JokerInstance{JokerId::J_CreditCard});
            break;
        default:
            break;
    }

    if (goToBlindSelect) {
        ante_ = 1;
        blindType_ = BlindType::Small;
        blindInfo_ = createBlindInfo(ante_, blindType_, static_cast<int>(stake_));
        if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
        if (challenge_ == ChallengeId::TheOmelette || challenge_ == ChallengeId::MadWorld ||
            (challenge_ == ChallengeId::Cruelty && blindType_ != BlindType::Boss)) {
            blindInfo_.rewardMoney = 0;
        }
        handsLeft_ = maxHands_;
        discardsLeft_ = maxDiscards_;
        roundScore_ = 0;
        hand_.clear();
        drawPile_ = fullDeck_;
        discardPile_.clear();
        phase_ = GamePhase::BlindSelect;
    } else {
        startBlind(1, BlindType::Small);
    }
}

void GameState::rollBossForCurrentAnte() {
    currentAnteBoss_ = rollRandomBoss(ante_, usedBossMask_, rng_);
    usedBossMask_ |= (1u << static_cast<uint32_t>(currentAnteBoss_));
}

void GameState::disableCurrentBossBlind(const char* reason) {
    blindInfo_.bossEffect = BossEffect::None;
    blindInfo_.description = reason;
    disabledJokerIndex_ = -1;
    forcedSelectedCardId_ = -1;
    verdantLeafCleared_ = true;
    for (Card& c : hand_) { c.debuffed = false; c.faceDown = false; }
    for (Card& c : drawPile_) { c.debuffed = false; c.faceDown = false; }
    for (Card& c : discardPile_) { c.debuffed = false; c.faceDown = false; }
}

void GameState::refreshCeruleanBellSelection() {
    if (blindInfo_.bossEffect != BossEffect::CeruleanBell || hand_.empty()) {
        forcedSelectedCardId_ = -1;
        return;
    }
    for (Card& c : hand_) {
        if (c.id == forcedSelectedCardId_) {
            c.selected = true;
            return;
        }
    }
    std::uniform_int_distribution<size_t> dist(0, hand_.size() - 1);
    Card& picked = hand_[dist(rng_)];
    forcedSelectedCardId_ = picked.id;
    picked.selected = true;
}

void GameState::rollCrimsonHeartDisabledJoker() {
    if (blindInfo_.bossEffect != BossEffect::CrimsonHeart || jokers_.empty()) {
        disabledJokerIndex_ = -1;
        return;
    }
    std::uniform_int_distribution<int> dist(0, static_cast<int>(jokers_.size()) - 1);
    disabledJokerIndex_ = dist(rng_);
}

bool GameState::isCardPlayedThisAnte(int cardId) const {
    return std::find(playedCardIdsThisAnte_.begin(), playedCardIdsThisAnte_.end(), cardId) !=
           playedCardIdsThisAnte_.end();
}

void GameState::startBlind(int ante, BlindType type) {
    const int effAnte = ante < 1 ? 1 : ante;
    if (type == BlindType::Boss && effAnte == ante_) {
        startBlind(effAnte, type, currentAnteBoss_);
    } else {
        const BlindInfo defaultBi = createBlindInfo(effAnte, type);
        startBlind(effAnte, type, defaultBi.bossEffect);
    }
}

void GameState::startBlind(int ante, BlindType type, BossEffect forcedBoss) {
    const int effAnte = ante < 1 ? 1 : ante;
    if (effAnte != ante_) {
        playedCardIdsThisAnte_.clear();
    }
    ante_ = effAnte;
    blindType_ = type;
    if (type == BlindType::Boss) {
        currentAnteBoss_ = forcedBoss;
        blindInfo_ = createBlindInfo(ante_, blindType_, forcedBoss, static_cast<int>(stake_));
    } else {
        blindInfo_ = createBlindInfo(ante_, blindType_, static_cast<int>(stake_));
    }
    if (deckType_ == DeckType::Plasma) {
        blindInfo_.targetScore *= 2;
    }
    if (challenge_ == ChallengeId::TheOmelette || challenge_ == ChallengeId::MadWorld ||
        (challenge_ == ChallengeId::Cruelty && blindType_ != BlindType::Boss)) {
        blindInfo_.rewardMoney = 0;
    }
    discardsUsedThisRound_ = 0;
    handsPlayedThisRoundCount_ = 0;
    handsPlayedThisRoundMask_ = 0;
    mouthLockedHand_ = HandType::None;
    disabledJokerIndex_ = -1;
    forcedSelectedCardId_ = -1;
    verdantLeafCleared_ = false;
    bossDisabledByLuchador_ = false;
    roundBonusHandSize_ = 0;
    for (auto it = pendingTags_.begin(); it != pendingTags_.end();) {
        if (*it == SkipTagId::Juggle) {
            roundBonusHandSize_ += 3;
            it = pendingTags_.erase(it);
        } else {
            ++it;
        }
    }

    // Chicot disables Boss Blind special effect
    if (ownsJoker(JokerId::J_Chicot) && blindInfo_.bossEffect != BossEffect::None) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled by Chicot!";
    }

    // Randomize per-round target suits/ranks/hands for stateful Jokers
    {
        std::uniform_int_distribution<int> suitStep(1, 3);
        std::uniform_int_distribution<int> suitDist(0, 3);
        std::uniform_int_distribution<int> rankDist(0, 12);
        std::uniform_int_distribution<int> handDist(static_cast<int>(HandType::HighCard),
                                                    static_cast<int>(HandType::StraightFlush));
        std::vector<int> deckSuits;
        std::vector<int> deckRanks;
        std::vector<int> deckCodes;
        for (const Card& dc : fullDeck_) {
            if (dc.enhancement != Enhancement::Stone) {
                deckSuits.push_back(static_cast<int>(dc.suit));
                deckRanks.push_back(static_cast<int>(dc.rank));
                deckCodes.push_back(static_cast<int>(dc.suit) * 13 + static_cast<int>(dc.rank));
            }
        }
        for (auto& j : jokers_) {
            if (j.id == JokerId::J_Ancient) {
                j.targetSuitOrRank = (std::max<int32_t>(0, j.targetSuitOrRank) + suitStep(rng_)) % 4;
            } else if (j.id == JokerId::J_Castle) {
                if (!deckSuits.empty()) {
                    std::uniform_int_distribution<size_t> dDist(0, deckSuits.size() - 1);
                    j.targetSuitOrRank = deckSuits[dDist(rng_)];
                } else {
                    j.targetSuitOrRank = suitDist(rng_);
                }
            } else if (j.id == JokerId::J_Mail) {
                if (!deckRanks.empty()) {
                    std::uniform_int_distribution<size_t> dDist(0, deckRanks.size() - 1);
                    j.targetSuitOrRank = deckRanks[dDist(rng_)];
                } else {
                    j.targetSuitOrRank = rankDist(rng_);
                }
            } else if (j.id == JokerId::J_TodoList) {
                int nextH = handDist(rng_);
                if (nextH == j.targetSuitOrRank) {
                    nextH = static_cast<int>(HandType::HighCard) +
                            ((nextH - static_cast<int>(HandType::HighCard) + 1) %
                             (static_cast<int>(HandType::StraightFlush) - static_cast<int>(HandType::HighCard) + 1));
                }
                j.targetSuitOrRank = nextH;
            } else if (j.id == JokerId::J_Idol) {
                if (!deckCodes.empty()) {
                    std::uniform_int_distribution<size_t> dDist(0, deckCodes.size() - 1);
                    j.targetSuitOrRank = deckCodes[dDist(rng_)];
                } else {
                    j.targetSuitOrRank = suitDist(rng_) * 13 + rankDist(rng_);
                }
            }
        }
    }

    // Ceremonial Dagger: destroy non-Eternal Joker to the right and add 2x its sell value to Mult
    for (size_t i = 0; i < jokers_.size(); ++i) {
        if (jokers_[i].isPerished()) continue;
        if (jokers_[i].id == JokerId::J_Ceremonial && i + 1 < jokers_.size() && !jokers_[i + 1].eternal) {
            const int gain = jokers_[i + 1].sellValue() * 2;
            jokers_[i].bonusMult += gain;
            jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(i + 1));
            emitJokerNotice(static_cast<int>(i), "+" + std::to_string(gain) + "M", true, false);
        }
    }

    // Madness: on Small or Big Blind, gain X0.5 Mult and destroy a random other non-Eternal Joker
    if (blindType_ == BlindType::Small || blindType_ == BlindType::Big) {
        for (size_t i = 0; i < jokers_.size(); ++i) {
            if (jokers_[i].isPerished()) continue;
            if (jokers_[i].id == JokerId::J_Madness) {
                jokers_[i].xMultHundredths += 50;
                if (jokers_.size() > 1) {
                    std::vector<size_t> victims;
                    victims.reserve(jokers_.size() - 1);
                    for (size_t k = 0; k < jokers_.size(); ++k) {
                        if (k != i && !jokers_[k].eternal) victims.push_back(k);
                    }
                    if (!victims.empty()) {
                        std::uniform_int_distribution<size_t> dist(0, victims.size() - 1);
                        const size_t victim = victims[dist(rng_)];
                        jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(victim));
                        if (victim < i) --i;
                    }
                }
                emitJokerNotice(static_cast<int>(i), "+X0.5", true, false);
            }
        }
    }

    // Marble Joker: add one Stone card to deck when Blind is selected (Blueprint/Brainstorm compatible)
    const int marbleCount = countEffectiveJokers(JokerId::J_Marble);
    if (marbleCount > 0) {
        std::uniform_int_distribution<int> suitDist(0, 3);
        std::uniform_int_distribution<int> rankDist(0, 12);
        for (int m = 0; m < marbleCount; ++m) {
            Card stone{};
            stone.suit = static_cast<Suit>(suitDist(rng_));
            stone.rank = static_cast<Rank>(rankDist(rng_));
            stone.enhancement = Enhancement::Stone;
            addCardToDeck(stone, false);
        }
        for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
            const int tgt = resolveEffectiveJokerIndex(i);
            if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Marble) {
                emitJokerNotice(i, "+Stone", false, false);
            }
        }
    }

    // Cartomancer: create a Tarot card when Blind is selected (must have room, Blueprint/Brainstorm compatible)
    const int cartomancerCount = countEffectiveJokers(JokerId::J_Cartomancer);
    int cartoCreated = 0;
    for (int c = 0; c < cartomancerCount && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++c) {
        pushConsumable(rollRandomTarot(), false);
        ++cartoCreated;
    }
    if (cartoCreated > 0) {
        for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
            const int tgt = resolveEffectiveJokerIndex(i);
            if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Cartomancer) {
                emitJokerNotice(i, "+Tarot", false, true);
            }
        }
    }

    // Riff-Raff: create up to 2 Common Jokers when Blind is selected (must have room, Blueprint/Brainstorm compatible)
    const int riffRaffCount = countEffectiveJokers(JokerId::J_RiffRaff);
    if (riffRaffCount > 0) {
        std::vector<JokerId> commons;
        for (int i = 0; i < totalJokerCount(); ++i) {
            JokerId jid = static_cast<JokerId>(i);
            if (getJokerDef(jid).rarity != 1) continue;
            if (jid == JokerId::J_Cavendish && !grosMichelExtinct_) continue;
            if (ownsJoker(JokerId::J_RingMaster) || !ownsJokerAny(jid)) commons.push_back(jid);
        }
        std::shuffle(commons.begin(), commons.end(), rng_);
        size_t ci = 0;
        int created = 0;
        for (int r = 0; r < riffRaffCount * 2 && static_cast<int>(jokers_.size()) < maxJokerSlots() && ci < commons.size(); ++r) {
            jokers_.push_back(JokerInstance{commons[ci++]});
            ++created;
        }
        if (created > 0) {
            for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                const int tgt = resolveEffectiveJokerIndex(i);
                if (tgt >= 0 && jokers_[tgt].id == JokerId::J_RiffRaff) {
                    emitJokerNotice(i, "+Joker", false, true);
                }
            }
        }
    }

    int bonusHands = 0;
    int bonusDiscards = 0;
    bool zeroDiscards = false;
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (jokers_[i].isPerished()) continue;
        const int tgt = resolveEffectiveJokerIndex(i);
        if (tgt < 0) continue;
        const JokerId effId = jokers_[tgt].id;
        if (jokers_[i].id == JokerId::J_Troubadour) bonusHands -= 1;
        else if (jokers_[i].id == JokerId::J_Drunkard) bonusDiscards += 1;
        else if (jokers_[i].id == JokerId::J_MerryAndy) bonusDiscards += 3;
        else if (effId == JokerId::J_Burglar) {
            bonusHands += 3;
            zeroDiscards = true;
            emitJokerNotice(i, "+3 Hands", false, false);
        }
    }

    handsLeft_ = std::max(1, maxHands_ + bonusHands);
    discardsLeft_ = zeroDiscards ? 0 : std::max(0, maxDiscards_ + bonusDiscards);
    if (blindInfo_.bossEffect == BossEffect::TheNeedle) {
        handsLeft_ = 1;
    } else if (blindInfo_.bossEffect == BossEffect::TheWater) {
        discardsLeft_ = 0;
    }

    // Amber Acorn shuffles all Jokers at start of Boss Blind
    if (blindInfo_.bossEffect == BossEffect::AmberAcorn && jokers_.size() > 1) {
        std::shuffle(jokers_.begin(), jokers_.end(), rng_);
    }
    // Crimson Heart disables 1 random Joker each hand
    rollCrimsonHeartDisabledJoker();

    roundScore_ = 0;
    lastPayout_ = 0;
    lastPayoutLines_.clear();
    phase_ = GamePhase::Playing;
    lastPlayed_.clear();
    lastBreakdown_ = ScoreBreakdown{};
    lastMessage_.clear();

    const bool pareidolia = ownsJoker(JokerId::J_Pareidolia);
    const bool smeared = ownsJoker(JokerId::J_Smeared);
    drawPile_ = fullDeck_;
    for (Card& c : drawPile_) {
        c.selected = false;
        c.faceDown = false;
        const bool keepPermanentDebuff = (challenge_ == ChallengeId::DoubleOrNothing && c.debuffed);
        c.debuffed = keepPermanentDebuff ||
                     isCardDebuffedByBlind(c, blindInfo_, pareidolia, smeared) ||
                     (blindInfo_.bossEffect == BossEffect::ThePillar && isCardPlayedThisAnte(c.id));
    }
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);

    hand_.clear();
    discardPile_.clear();
    drawUpToHandSize();

    // Certificate: when round begins, add a random playing card with a random Seal to deck and hand (Blueprint/Brainstorm compatible)
    const int certCount = countEffectiveJokers(JokerId::J_Certificate);
    if (certCount > 0) {
        std::uniform_int_distribution<int> suitDist(0, 3);
        std::uniform_int_distribution<int> rankDist(0, 12);
        std::uniform_int_distribution<int> sealDist(1, 4);
        for (int k = 0; k < certCount; ++k) {
            Card cert{};
            cert.suit = static_cast<Suit>(suitDist(rng_));
            cert.rank = static_cast<Rank>(rankDist(rng_));
            cert.seal = static_cast<Seal>(sealDist(rng_));
            addCardToDeck(cert, false);
            Card inHand = fullDeck_.back();
            inHand.selected = false;
            inHand.debuffed = isCardDebuffedByBlind(inHand, blindInfo_, pareidolia, smeared);
            hand_.push_back(inHand);
        }
        for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
            const int tgt = resolveEffectiveJokerIndex(i);
            if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Certificate) {
                emitJokerNotice(i, "+Card", false, false);
            }
        }
    }

    sortHand(sortMode_);
    refreshCeruleanBellSelection();
}

void GameState::triggerPerkeoOnLeaveShop() {
    if (phase_ != GamePhase::Shop || consumables_.empty()) return;
    const int perkeos = countEffectiveJokers(JokerId::J_Perkeo);
    if (perkeos <= 0) return;
    std::uniform_int_distribution<size_t> dist(0, consumables_.size() - 1);
    for (int p = 0; p < perkeos; ++p) {
        const ConsumableId chosen = consumables_[dist(rng_)];
        pushConsumable(chosen, true);
    }
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        const int tgt = resolveEffectiveJokerIndex(i);
        if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Perkeo) {
            emitJokerNotice(i, "Copy!", false, true);
        }
    }
}

void GameState::openBlindSelectForNext() {
    triggerPerkeoOnLeaveShop();
    ++roundNumber_;
    if (blindType_ == BlindType::Small) {
        blindType_ = BlindType::Big;
    } else if (blindType_ == BlindType::Big) {
        blindType_ = BlindType::Boss;
    } else {
        ++ante_;
        blindType_ = BlindType::Small;
        skippedBlindsMask_ = 0;
        playedCardIdsThisAnte_.clear();
        rollBossForCurrentAnte();
        rollVoucherForCurrentAnte();
        rollTagsForCurrentAnte();
    }
    blindInfo_ = (blindType_ == BlindType::Boss)
        ? createBlindInfo(ante_, blindType_, currentAnteBoss_, static_cast<int>(stake_))
        : createBlindInfo(ante_, blindType_, static_cast<int>(stake_));
    if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
    if (challenge_ == ChallengeId::TheOmelette || challenge_ == ChallengeId::MadWorld ||
        (challenge_ == ChallengeId::Cruelty && blindType_ != BlindType::Boss)) {
        blindInfo_.rewardMoney = 0;
    }
    roundScore_ = 0;
    handsLeft_ = maxHands_;
    discardsLeft_ = maxDiscards_;
    phase_ = GamePhase::BlindSelect;
}

void GameState::startSelectedBlind() {
    startBlind(ante_, blindType_);
}

void GameState::rollTagsForCurrentAnte() {
    const bool noJokers = (challenge_ == ChallengeId::Jokerless || challenge_ == ChallengeId::BramPoker);
    std::vector<SkipTagId> pool;
    for (int i = 0; i < static_cast<int>(SkipTagId::Count); ++i) {
        const SkipTagId tid = static_cast<SkipTagId>(i);
        if (noJokers && (tid == SkipTagId::Buffoon || tid == SkipTagId::TopUp ||
                         tid == SkipTagId::Uncommon || tid == SkipTagId::Rare ||
                         tid == SkipTagId::Foil || tid == SkipTagId::Holographic ||
                         tid == SkipTagId::Polychrome || tid == SkipTagId::Negative)) {
            continue;
        }
        pool.push_back(tid);
    }
    if (pool.size() < 2) {
        smallBlindTag_ = SkipTagId::Investment;
        bigBlindTag_ = SkipTagId::Charm;
        return;
    }
    std::shuffle(pool.begin(), pool.end(), rng_);
    smallBlindTag_ = pool[0];
    bigBlindTag_ = pool[1];
}

void GameState::applySkipTag(SkipTagId tag) {
    const SkipTagDef& tdef = getSkipTagDef(tag);
    switch (tag) {
        case SkipTagId::Speed:
            money_ += blindsSkippedThisRun_ * 5;
            lastMessage_ = std::string(tdef.name) + ": +$" + std::to_string(blindsSkippedThisRun_ * 5) + "!";
            break;
        case SkipTagId::Economy: {
            const int gain = std::min(40, std::max(0, money_));
            money_ += gain;
            lastMessage_ = std::string(tdef.name) + ": +$" + std::to_string(gain) + "!";
            break;
        }
        case SkipTagId::Orbital: {
            std::uniform_int_distribution<int> hDist(static_cast<int>(HandType::HighCard),
                                                     static_cast<int>(HandType::StraightFlush));
            const HandType ht = static_cast<HandType>(hDist(rng_));
            upgradeHandLevel(ht, 3);
            lastMessage_ = std::string(tdef.name) + ": " + handTypeName(ht) + " +3 Levels!";
            break;
        }
        case SkipTagId::Boss:
            rollBossForCurrentAnte();
            if (blindType_ == BlindType::Boss) {
                blindInfo_ = createBlindInfo(ante_, BlindType::Boss, currentAnteBoss_, static_cast<int>(stake_));
                if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
                if (challenge_ == ChallengeId::TheOmelette || challenge_ == ChallengeId::MadWorld) {
                    blindInfo_.rewardMoney = 0;
                }
            }
            lastMessage_ = std::string(tdef.name) + ": Boss rerolled to " +
                           createBlindInfo(ante_, BlindType::Boss, currentAnteBoss_).name + "!";
            break;
        case SkipTagId::TopUp: {
            if (challenge_ == ChallengeId::Jokerless || challenge_ == ChallengeId::BramPoker) {
                lastMessage_ = "Top-Up Tag: Jokers banned in this Challenge!";
                break;
            }
            std::vector<JokerId> commons;
            for (int i = 0; i < totalJokerCount(); ++i) {
                const JokerId jid = static_cast<JokerId>(i);
                if (getJokerDef(jid).rarity != 1) continue;
                if (jid == JokerId::J_Cavendish && !grosMichelExtinct_) continue;
                if (ownsJoker(JokerId::J_RingMaster) || !ownsJokerAny(jid)) commons.push_back(jid);
            }
            std::shuffle(commons.begin(), commons.end(), rng_);
            int added = 0;
            for (size_t i = 0; i < commons.size() && added < 2; ++i) {
                if (addJoker(commons[i])) ++added;
            }
            lastMessage_ = std::string(tdef.name) + ": created " + std::to_string(added) + " Common Joker(s)!";
            break;
        }
        case SkipTagId::Charm:
            if (phase_ == GamePhase::BoosterPack) {
                pendingPackQueue_.push_back({BoosterPackType::MegaArcana, GamePhase::BlindSelect});
            } else {
                openBoosterPack(BoosterPackType::MegaArcana, GamePhase::BlindSelect);
            }
            break;
        case SkipTagId::Meteor:
            if (phase_ == GamePhase::BoosterPack) {
                pendingPackQueue_.push_back({BoosterPackType::MegaCelestial, GamePhase::BlindSelect});
            } else {
                openBoosterPack(BoosterPackType::MegaCelestial, GamePhase::BlindSelect);
            }
            break;
        case SkipTagId::Standard:
            if (phase_ == GamePhase::BoosterPack) {
                pendingPackQueue_.push_back({BoosterPackType::MegaStandard, GamePhase::BlindSelect});
            } else {
                openBoosterPack(BoosterPackType::MegaStandard, GamePhase::BlindSelect);
            }
            break;
        case SkipTagId::Buffoon:
            if (challenge_ == ChallengeId::Jokerless || challenge_ == ChallengeId::BramPoker) {
                lastMessage_ = "Buffoon Tag: Jokers banned in this Challenge!";
                break;
            }
            if (phase_ == GamePhase::BoosterPack) {
                pendingPackQueue_.push_back({BoosterPackType::MegaBuffoon, GamePhase::BlindSelect});
            } else {
                openBoosterPack(BoosterPackType::MegaBuffoon, GamePhase::BlindSelect);
            }
            break;
        default:
            // Deferred tag (Investment, Juggle, Double, Coupon, D6, Uncommon, Rare, Negative/Foil/Holo/Poly)
            if (pendingTags_.size() < 12) {
                pendingTags_.push_back(tag);
            }
            lastMessage_ = std::string("Gained ") + tdef.name + ": " + tdef.shortDesc;
            break;
    }
}

bool GameState::skipCurrentBlind() {
    if (phase_ != GamePhase::BlindSelect) return false;
    if (blindType_ == BlindType::Boss) return false; // Cannot skip Boss Blind

    const SkipTagId tag = (blindType_ == BlindType::Small) ? smallBlindTag_ : bigBlindTag_;
    ++blindsSkippedThisRun_;

    if (blindType_ == BlindType::Small) {
        skippedBlindsMask_ |= 0x01u;
        blindType_ = BlindType::Big;
    } else if (blindType_ == BlindType::Big) {
        skippedBlindsMask_ |= 0x02u;
        blindType_ = BlindType::Boss;
    }
    blindInfo_ = (blindType_ == BlindType::Boss)
        ? createBlindInfo(ante_, blindType_, currentAnteBoss_, static_cast<int>(stake_))
        : createBlindInfo(ante_, blindType_, static_cast<int>(stake_));
    if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
    if (challenge_ == ChallengeId::TheOmelette || challenge_ == ChallengeId::MadWorld ||
        (challenge_ == ChallengeId::Cruelty && blindType_ != BlindType::Boss)) {
        blindInfo_.rewardMoney = 0;
    }

    int copies = 1;
    if (tag != SkipTagId::Double) {
        for (auto it = pendingTags_.begin(); it != pendingTags_.end();) {
            if (*it == SkipTagId::Double) {
                ++copies;
                it = pendingTags_.erase(it);
            } else {
                ++it;
            }
        }
    }
    for (int c = 0; c < copies; ++c) {
        applySkipTag(tag);
    }
    return true;
}

bool GameState::isJokerActiveAt(int idx) const {
    if (idx < 0 || idx >= static_cast<int>(jokers_.size())) return false;
    if (jokers_[idx].isPerished()) return false;
    if (phase_ == GamePhase::Playing && idx == disabledJokerIndex_) return false;
    return true;
}

int GameState::resolveEffectiveJokerIndex(int idx, int depth) const {
    if (depth > 4 || !isJokerActiveAt(idx)) return -1;
    const JokerId id = jokers_[idx].id;
    if (id == JokerId::J_Blueprint) {
        if (idx + 1 < static_cast<int>(jokers_.size())) {
            return resolveEffectiveJokerIndex(idx + 1, depth + 1);
        }
        return -1;
    }
    if (id == JokerId::J_Brainstorm) {
        if (!jokers_.empty() && idx != 0) {
            return resolveEffectiveJokerIndex(0, depth + 1);
        }
        return -1;
    }
    return idx;
}

bool GameState::ownsJoker(JokerId id) const {
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (isJokerActiveAt(i) && jokers_[i].id == id) return true;
    }
    return false;
}

bool GameState::ownsJokerAny(JokerId id) const {
    for (const auto& j : jokers_) {
        if (j.id == id) return true;
    }
    return false;
}

int GameState::countOwnedJokers(JokerId id) const {
    int count = 0;
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (isJokerActiveAt(i) && jokers_[i].id == id) ++count;
    }
    return count;
}

int GameState::countEffectiveJokers(JokerId id) const {
    int count = 0;
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        const int target = resolveEffectiveJokerIndex(i);
        if (target >= 0 && jokers_[target].id == id) ++count;
    }
    return count;
}

void GameState::emitJokerNotice(int idx, const std::string& text, bool isMult, bool isGold) {
    if (text.empty()) return;
    pendingJokerNotices_.push_back(JokerNoticeEvent{idx, text, isMult, isGold});
}

bool GameState::isPlanetUnlocked(ConsumableId id) const {
    if (!isSecretPlanet(id)) return true;
    const HandType target = getConsumableDef(id).targetHand;
    return handLevels_[static_cast<size_t>(target)].timesPlayed > 0;
}

ConsumableId GameState::rollRandomPlanet() {
    std::vector<ConsumableId> pool;
    pool.reserve(planetCount());
    for (int i = 0; i < planetCount(); ++i) {
        const ConsumableId pid = static_cast<ConsumableId>(planetStartIndex() + i);
        if (isPlanetUnlocked(pid)) pool.push_back(pid);
    }
    if (pool.empty()) return ConsumableId::Pluto;
    std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
    return pool[dist(rng_)];
}

ConsumableId GameState::rollRandomTarot() {
    std::uniform_int_distribution<int> dist(0, tarotCount() - 1);
    return static_cast<ConsumableId>(tarotStartIndex() + dist(rng_));
}

ConsumableId GameState::rollRandomSpectral(bool includeRare) {
    if (includeRare) {
        std::uniform_int_distribution<int> rareRoll(0, 99);
        const int r = rareRoll(rng_);
        if (r < 3) return ConsumableId::TheSoul;
        if (r < 6) return ConsumableId::BlackHole;
    }
    // 16 standard Spectrals (Familiar .. Cryptid)
    std::uniform_int_distribution<int> dist(0, spectralCount() - 3);
    return static_cast<ConsumableId>(spectralStartIndex() + dist(rng_));
}

bool GameState::ownsVoucher(VoucherId id) const {
    const uint32_t idx = static_cast<uint32_t>(id);
    if (idx >= static_cast<uint32_t>(VoucherId::Count)) return false;
    return (ownedVouchersMask_ & (1u << idx)) != 0;
}

int GameState::ownedVoucherCount() const {
    int c = 0;
    for (uint32_t i = 0; i < static_cast<uint32_t>(VoucherId::Count); ++i) {
        if (ownedVouchersMask_ & (1u << i)) ++c;
    }
    return c;
}

int GameState::applyShopDiscount(int basePrice) const {
    if (basePrice <= 0) return 0;
    int price = basePrice;
    if (ownsVoucher(VoucherId::Liquidation)) {
        price = std::max(1, price / 2);
    } else if (ownsVoucher(VoucherId::ClearanceSale)) {
        price = std::max(1, (price * 3) / 4);
    }
    if (challenge_ == ChallengeId::Inflation) {
        price += inflationExtraCost_;
    }
    return price;
}

int GameState::shopVoucherPrice() const {
    return applyShopDiscount(getVoucherDef(shopVoucherId_).cost);
}

int GameState::baseRerollCost() const {
    int cost = 5;
    if (ownsVoucher(VoucherId::RerollSurplus)) cost -= 2;
    if (ownsVoucher(VoucherId::RerollGlut)) cost -= 2;
    return std::max(1, cost);
}

HandType GameState::mostPlayedHandType() const {
    int maxPlayed = 0;
    HandType topHand = HandType::None;
    for (size_t t = 1; t < static_cast<size_t>(HandType::Count); ++t) {
        if (t == static_cast<size_t>(HandType::RoyalFlush)) continue;
        if (handLevels_[t].timesPlayed > maxPlayed) {
            maxPlayed = handLevels_[t].timesPlayed;
            topHand = static_cast<HandType>(t);
        }
    }
    return topHand;
}

Edition GameState::rollCardEdition(int extraMult) {
    int mult = extraMult;
    if (ownsVoucher(VoucherId::GlowUp)) mult *= 4;
    else if (ownsVoucher(VoucherId::Hone)) mult *= 2;
    std::uniform_int_distribution<int> roll(0, 999);
    const int r = roll(rng_);
    if (r < 3 * mult)  return Edition::Negative;
    if (r < 6 * mult)  return Edition::Polychrome;
    if (r < 20 * mult) return Edition::Holographic;
    if (r < 40 * mult) return Edition::Foil;
    return Edition::Base;
}

void GameState::rollVoucherForCurrentAnte() {
    std::vector<VoucherId> eligible;
    for (int i = 0; i < static_cast<int>(VoucherId::Count); ++i) {
        const VoucherId vid = static_cast<VoucherId>(i);
        if (ownsVoucher(vid)) continue;
        const VoucherDef& def = getVoucherDef(vid);
        if (def.hasPrerequisite && !ownsVoucher(def.prerequisite)) continue;
        eligible.push_back(vid);
    }
    if (eligible.empty()) {
        hasShopVoucher_ = false;
        shopVoucherSold_ = true;
        return;
    }
    std::uniform_int_distribution<size_t> dist(0, eligible.size() - 1);
    shopVoucherId_ = eligible[dist(rng_)];
    hasShopVoucher_ = true;
    shopVoucherSold_ = false;
}

void GameState::populateShopPacks() {
    shopPacks_.clear();
    const bool noBuffoon = (challenge_ == ChallengeId::Jokerless || challenge_ == ChallengeId::BramPoker);
    std::uniform_int_distribution<int> famRoll(0, 99);
    std::uniform_int_distribution<int> sizeRoll(0, 99);
    for (int i = 0; i < 2; ++i) {
        int fam = 0;
        if (noBuffoon) {
            const int fr = famRoll(rng_);
            // 29% Arcana, 29% Celestial, 28% Standard, 14% Spectral (no Buffoon)
            fam = (fr < 29) ? 0 : ((fr < 58) ? 1 : ((fr < 86) ? 2 : 4));
        } else {
            const int fr = famRoll(rng_);
            // 22% Arcana, 22% Celestial, 22% Standard, 22% Buffoon, 12% Spectral
            fam = (fr < 22) ? 0 : ((fr < 44) ? 1 : ((fr < 66) ? 2 : ((fr < 88) ? 3 : 4)));
        }
        const int sr = sizeRoll(rng_);
        const int sz = (sr < 60) ? 0 : ((sr < 88) ? 1 : 2); // 60% Normal, 28% Jumbo, 12% Mega
        const BoosterPackType ptype = static_cast<BoosterPackType>(fam * 3 + sz);
        const BoosterPackDef& pdef = getBoosterPackDef(ptype);
        BoosterPackOffer po{};
        po.type = ptype;
        po.price = (pdef.family == BoosterPackFamily::Celestial && ownsJoker(JokerId::J_Astronomer))
                       ? 0
                       : applyShopDiscount(pdef.cost);
        po.sold = false;
        shopPacks_.push_back(po);
    }
}

JokerId GameState::rollWeightedShopJoker(const std::vector<JokerId>& exclude) {
    // Authentic Balatro Shop / Buffoon rarity weights: 70% Common, 25% Uncommon, 5% Rare, 0% Legendary
    std::uniform_int_distribution<int> rRoll(0, 99);
    const int rr = rRoll(rng_);
    const int wantRarity = (rr < 70) ? 1 : ((rr < 95) ? 2 : 3);
    const bool hasShowman = ownsJoker(JokerId::J_RingMaster);

    auto collectByRarity = [&](int rarity) {
        std::vector<JokerId> out;
        for (int i = 0; i < totalJokerCount(); ++i) {
            const JokerId id = static_cast<JokerId>(i);
            if (getJokerDef(id).rarity != rarity) continue;
            if (id == JokerId::J_Cavendish && !grosMichelExtinct_) continue;
            if (!hasShowman && ownsJokerAny(id)) continue;
            if (!hasShowman && std::find(exclude.begin(), exclude.end(), id) != exclude.end()) continue;
            out.push_back(id);
        }
        return out;
    };

    std::vector<JokerId> pool = collectByRarity(wantRarity);
    if (pool.empty()) pool = collectByRarity(1);
    if (pool.empty()) pool = collectByRarity(2);
    if (pool.empty()) pool = collectByRarity(3);
    if (pool.empty()) return JokerId::Joker;
    std::uniform_int_distribution<size_t> pick(0, pool.size() - 1);
    return pool[pick(rng_)];
}

void GameState::populateShopOffers() {
    shopOffers_.clear();

    const int edMult = (deckType_ == DeckType::Ghost) ? 2 : 1;
    std::uniform_int_distribution<int> stickerRoll(0, 99);
    const int stakeInt = static_cast<int>(stake_);
    auto applyOfferStickers = [&](ShopOffer& offer) {
        if (challenge_ == ChallengeId::NonPerishable) {
            offer.eternal = true;
        } else if (stakeInt >= static_cast<int>(StakeId::Black) &&
                   isEternalCompatible(offer.jokerId) && stickerRoll(rng_) < 30) {
            offer.eternal = true;
        } else if (stakeInt >= static_cast<int>(StakeId::Orange) &&
                   isPerishableCompatible(offer.jokerId) && stickerRoll(rng_) < 30) {
            offer.perishable = true;
        }
        if (stakeInt >= static_cast<int>(StakeId::Gold) && stickerRoll(rng_) < 30) {
            offer.rental = true;
            offer.price = 1;
        }
    };

    const bool noShopJokers = (challenge_ == ChallengeId::Jokerless || challenge_ == ChallengeId::BramPoker);
    std::vector<JokerId> usedJokers;
    if (!noShopJokers) {
        for (int i = 0; i < 2; ++i) {
            const JokerId jid = rollWeightedShopJoker(usedJokers);
            usedJokers.push_back(jid);
            ShopOffer offer{};
            offer.type = ShopOffer::Type::Joker;
            offer.jokerId = jid;
            offer.edition = rollCardEdition(edMult);
            offer.price = applyShopDiscount(getJokerDef(jid).cost + editionExtraCost(offer.edition));
            applyOfferStickers(offer);
            shopOffers_.push_back(offer);
        }
    }

    {
        ConsumableId pid = rollRandomPlanet();
        if (deckType_ == DeckType::Nebula || ownsVoucher(VoucherId::Telescope)) {
            const HandType topHand = mostPlayedHandType();
            if (topHand != HandType::None) {
                pid = planetForHandType(topHand);
            }
        }
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Consumable;
        offer.consumableId = pid;
        offer.price = ownsJoker(JokerId::J_Astronomer) ? 0 : applyShopDiscount(getConsumableDef(pid).cost);
        shopOffers_.push_back(offer);
    }

    {
        const bool ghostSpectral = (deckType_ == DeckType::Ghost && (std::uniform_int_distribution<int>(0, 2)(rng_) == 0));
        const ConsumableId tid = ghostSpectral ? rollRandomSpectral(false) : rollRandomTarot();
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Consumable;
        offer.consumableId = tid;
        offer.price = applyShopDiscount(getConsumableDef(tid).cost);
        shopOffers_.push_back(offer);
    }

    int extraSlots = 0;
    if (deckType_ == DeckType::Zodiac) ++extraSlots;
    if (ownsVoucher(VoucherId::Overstock)) ++extraSlots;
    if (ownsVoucher(VoucherId::OverstockPlus)) ++extraSlots;
    extraSlots = std::min(extraSlots, 2); // Keep shop top row clean (max 6 slots)

    std::uniform_int_distribution<int> coinFlip(0, 2);
    for (int s = 0; s < extraSlots; ++s) {
        const int kind = coinFlip(rng_);
        if (kind == 0 && !noShopJokers) {
            const JokerId jid = rollWeightedShopJoker(usedJokers);
            usedJokers.push_back(jid);
            ShopOffer offer{};
            offer.type = ShopOffer::Type::Joker;
            offer.jokerId = jid;
            offer.edition = rollCardEdition(edMult);
            offer.price = applyShopDiscount(getJokerDef(offer.jokerId).cost + editionExtraCost(offer.edition));
            applyOfferStickers(offer);
            shopOffers_.push_back(offer);
        } else {
            const bool isPlanet = (kind == 1);
            const ConsumableId cid = isPlanet ? rollRandomPlanet() : rollRandomTarot();
            ShopOffer offer{};
            offer.type = ShopOffer::Type::Consumable;
            offer.consumableId = cid;
            offer.price = (isPlanet && ownsJoker(JokerId::J_Astronomer))
                              ? 0
                              : applyShopDiscount(getConsumableDef(cid).cost);
            shopOffers_.push_back(offer);
        }
    }
}

void GameState::enterShop() {
    phase_ = GamePhase::Shop;
    rerollCost_ = baseRerollCost();
    freeRerollsLeft_ = countOwnedJokers(JokerId::J_Chaos);
    lastMessage_ = "Welcome to the Shop!";
    populateShopOffers();
    populateShopPacks();

    // Consume Shop-triggered Skip Tags
    bool couponActive = false;
    for (auto it = pendingTags_.begin(); it != pendingTags_.end();) {
        const SkipTagId t = *it;
        bool consumed = false;
        if (t == SkipTagId::D6) {
            rerollCost_ = 0;
            consumed = true;
        } else if (t == SkipTagId::Coupon) {
            couponActive = true;
            consumed = true;
        } else if (t == SkipTagId::Uncommon || t == SkipTagId::Rare) {
            const bool noJokers = (challenge_ == ChallengeId::Jokerless || challenge_ == ChallengeId::BramPoker);
            if (!noJokers) {
                const int wantRarity = (t == SkipTagId::Rare) ? 3 : 2;
                std::vector<JokerId> rpool;
                for (int i = 0; i < totalJokerCount(); ++i) {
                    const JokerId jid = static_cast<JokerId>(i);
                    if (getJokerDef(jid).rarity == wantRarity && (ownsJoker(JokerId::J_RingMaster) || !ownsJokerAny(jid))) {
                        rpool.push_back(jid);
                    }
                }
                if (!rpool.empty() && !shopOffers_.empty()) {
                    std::uniform_int_distribution<size_t> d(0, rpool.size() - 1);
                    shopOffers_[0].type = ShopOffer::Type::Joker;
                    shopOffers_[0].jokerId = rpool[d(rng_)];
                    shopOffers_[0].price = 0;
                    shopOffers_[0].sold = false;
                }
            }
            consumed = true;
        } else if (t == SkipTagId::Negative || t == SkipTagId::Foil ||
                   t == SkipTagId::Holographic || t == SkipTagId::Polychrome) {
            Edition ed = Edition::Foil;
            if (t == SkipTagId::Negative) ed = Edition::Negative;
            else if (t == SkipTagId::Holographic) ed = Edition::Holographic;
            else if (t == SkipTagId::Polychrome) ed = Edition::Polychrome;
            for (auto& o : shopOffers_) {
                if (o.type == ShopOffer::Type::Joker && o.edition == Edition::Base) {
                    o.edition = ed;
                    o.price = 0;
                    break;
                }
            }
            consumed = true;
        }
        if (consumed) it = pendingTags_.erase(it);
        else ++it;
    }

    if (couponActive) {
        for (auto& o : shopOffers_) o.price = 0;
        for (auto& p : shopPacks_) p.price = 0;
        lastMessage_ = "Coupon Tag: Shop cards & packs are FREE!";
    }
}

void GameState::advanceToNextBlind() {
    triggerPerkeoOnLeaveShop();
    ++roundNumber_;
    if (blindType_ == BlindType::Small) {
        startBlind(ante_, BlindType::Big);
    } else if (blindType_ == BlindType::Big) {
        startBlind(ante_, BlindType::Boss, currentAnteBoss_);
    } else {
        ++ante_;
        skippedBlindsMask_ = 0;
        playedCardIdsThisAnte_.clear();
        rollBossForCurrentAnte();
        rollVoucherForCurrentAnte();
        rollTagsForCurrentAnte();
        startBlind(ante_, BlindType::Small);
    }
}

bool GameState::rollDrawFaceDown(const Card& card) {
    if (challenge_ == ChallengeId::XRayVision) {
        std::uniform_int_distribution<int> xr(1, 4);
        if (xr(rng_) == 1) return true;
    }
    switch (blindInfo_.bossEffect) {
        case BossEffect::TheHouse:
            return handsPlayedThisRoundCount_ == 0 && discardsUsedThisRound_ == 0;
        case BossEffect::TheFish:
            return handsPlayedThisRoundCount_ > 0;
        case BossEffect::TheMark:
            return card.enhancement != Enhancement::Stone &&
                   (card.isFaceCard() || ownsJoker(JokerId::J_Pareidolia));
        case BossEffect::TheWheel: {
            const int probMult = 1 << std::min(countOwnedJokers(JokerId::J_Oops), 10);
            std::uniform_int_distribution<int> dist(1, 7);
            return dist(rng_) <= probMult;
        }
        default:
            return false;
    }
}

void GameState::drawFixedCards(int count) {
    for (int i = 0; i < count && !drawPile_.empty(); ++i) {
        Card c = drawPile_.back();
        drawPile_.pop_back();
        c.selected = false;
        c.faceDown = rollDrawFaceDown(c);
        hand_.push_back(c);
    }
}

void GameState::drawUpToHandSize() {
    int targetSize = handSize_ + roundBonusHandSize_;
    if (blindInfo_.bossEffect == BossEffect::TheManacle) targetSize -= 1;
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (jokers_[i].isPerished()) continue;
        const auto& j = jokers_[i];
        if (j.id == JokerId::J_Juggler) targetSize += 1;
        else if (j.id == JokerId::J_Troubadour) targetSize += 2;
        else if (j.id == JokerId::J_MerryAndy) targetSize -= 1;
        else if (j.id == JokerId::J_Stuntman) targetSize -= 2;
        else if (j.id == JokerId::J_TurtleBean) targetSize += std::max(0, static_cast<int>(j.counter));
    }
    if (challenge_ == ChallengeId::LuxuryTax) {
        targetSize -= std::max(0, money_) / 5;
    }
    targetSize = std::max(1, targetSize);
    while (static_cast<int>(hand_.size()) < targetSize && !drawPile_.empty()) {
        Card c = drawPile_.back();
        drawPile_.pop_back();
        c.selected = false;
        c.faceDown = rollDrawFaceDown(c);
        hand_.push_back(c);
    }
}

bool GameState::toggleSelectCard(int handIndex) {
    if (phase_ != GamePhase::Playing && !(phase_ == GamePhase::BoosterPack && !hand_.empty())) return false;
    if (handIndex < 0 || handIndex >= static_cast<int>(hand_.size())) return false;

    Card& c = hand_[handIndex];
    if (c.selected) {
        if (blindInfo_.bossEffect == BossEffect::CeruleanBell && c.id == forcedSelectedCardId_) {
            return false; // Cerulean Bell forces this card to stay selected
        }
        c.selected = false;
        return true;
    }
    if (selectedCount() >= kMaxSelectedCards) {
        return false;
    }
    c.selected = true;
    return true;
}

void GameState::clearSelection() {
    for (Card& c : hand_) {
        if (blindInfo_.bossEffect == BossEffect::CeruleanBell && c.id == forcedSelectedCardId_) {
            c.selected = true;
        } else {
            c.selected = false;
        }
    }
}

int GameState::selectedCount() const {
    int count = 0;
    for (const Card& c : hand_) {
        if (c.selected) ++count;
    }
    return count;
}

std::vector<Card> GameState::getSelectedCards() const {
    std::vector<Card> out;
    out.reserve(kMaxSelectedCards);
    for (const Card& c : hand_) {
        if (c.selected) {
            out.push_back(c);
        }
    }
    return out;
}

void GameState::sortHand(SortMode mode) {
    sortMode_ = mode;
    if (mode == SortMode::ByRank) {
        std::sort(hand_.begin(), hand_.end(), [](const Card& a, const Card& b) {
            if (a.rank != b.rank) return static_cast<int>(a.rank) > static_cast<int>(b.rank);
            return static_cast<int>(a.suit) < static_cast<int>(b.suit);
        });
    } else {
        auto suitOrder = [](Suit s) -> int {
            switch (s) {
                case Suit::Spades:   return 0;
                case Suit::Hearts:   return 1;
                case Suit::Clubs:    return 2;
                case Suit::Diamonds: return 3;
            }
            return 4;
        };
        std::sort(hand_.begin(), hand_.end(), [&](const Card& a, const Card& b) {
            const int sa = suitOrder(a.suit);
            const int sb = suitOrder(b.suit);
            if (sa != sb) return sa < sb;
            return static_cast<int>(a.rank) > static_cast<int>(b.rank);
        });
    }
}

bool GameState::moveHandCardLeft(int handIndex) {
    if (phase_ != GamePhase::Playing && !packHasHand()) return false;
    if (handIndex <= 0 || handIndex >= static_cast<int>(hand_.size())) return false;
    std::swap(hand_[handIndex], hand_[handIndex - 1]);
    return true;
}

bool GameState::moveHandCardRight(int handIndex) {
    if (phase_ != GamePhase::Playing && !packHasHand()) return false;
    if (handIndex < 0 || handIndex + 1 >= static_cast<int>(hand_.size())) return false;
    std::swap(hand_[handIndex], hand_[handIndex + 1]);
    return true;
}

HandEvaluation GameState::previewSelectedHand() const {
    return evaluateHand(getSelectedCards(), extractHandEvalRules(jokers_, disabledJokerIndex_));
}

JokerScoringContext GameState::buildJokerScoringContext(HandType playedType,
                                                        bool isPreview,
                                                        const std::vector<Card>* heldCards) const {
    JokerScoringContext ctx{};
    ctx.remainingDeckCards = static_cast<int>(drawPile_.size());
    ctx.fullDeckSize = static_cast<int>(fullDeck_.size());
    for (const Card& c : fullDeck_) {
        if (c.enhancement == Enhancement::Steel) ++ctx.steelCardsInDeck;
        if (c.enhancement == Enhancement::Stone) ++ctx.stoneCardsInDeck;
        if (c.enhancement != Enhancement::None) ++ctx.enhancedCardsInDeck;
    }
    ctx.money = money_;
    ctx.tarotsUsedThisRun = tarotsUsedThisRun_;
    ctx.blindsSkippedThisRun = blindsSkippedThisRun_;
    ctx.maxJokerSlots = maxJokerSlots();
    ctx.heldCards = heldCards;
    ctx.halveBaseChipsMult = (blindInfo_.bossEffect == BossEffect::TheFlint);
    ctx.disabledJokerIndex = disabledJokerIndex_;
    ctx.balanceChipsMult = (deckType_ == DeckType::Plasma);

    if (playedType != HandType::None && playedType != HandType::Count) {
        const HandType key = (playedType == HandType::RoyalFlush) ? HandType::StraightFlush : playedType;
        const size_t keyIdx = static_cast<size_t>(key);
        ctx.handTimesPlayed = handLevels_[keyIdx].timesPlayed + (isPreview ? 1 : 1);
        ctx.handPlayedThisRound = (handsPlayedThisRoundMask_ & (1u << keyIdx)) != 0;
    }
    return ctx;
}

void GameState::applyPreScoringJokerScaling(const HandEvaluation& eval) {
    if (eval.type == HandType::None) return;

    const HandType key = (eval.type == HandType::RoyalFlush) ? HandType::StraightFlush : eval.type;
    const size_t keyIdx = static_cast<size_t>(key);

    // Check if any non-debuffed scoring card is a face card (for Ride the Bus)
    bool hasScoringFace = false;
    int scoredTwos = 0;
    for (int idx : eval.scoringIndices) {
        const Card& c = lastPlayed_[idx];
        if (c.debuffed || c.enhancement == Enhancement::Stone) continue;
        if (c.isFaceCard()) hasScoringFace = true;
        if (c.rank == Rank::Two) ++scoredTwos;
    }

    // Check if played hand is tied for or strictly the most-played hand (for Obelisk)
    int maxPlayed = 0;
    for (size_t t = 1; t < static_cast<size_t>(HandType::Count); ++t) {
        if (t == static_cast<size_t>(HandType::RoyalFlush)) continue;
        if (handLevels_[t].timesPlayed > maxPlayed) {
            maxPlayed = handLevels_[t].timesPlayed;
        }
    }
    const bool isMostPlayed = (maxPlayed > 0 && handLevels_[keyIdx].timesPlayed >= maxPlayed);

    for (int idxJ = 0; idxJ < static_cast<int>(jokers_.size()); ++idxJ) {
        if (!isJokerActiveAt(idxJ)) continue;
        auto& j = jokers_[idxJ];
        switch (j.id) {
            case JokerId::J_GreenJoker:
                j.bonusMult += 1;
                emitJokerNotice(idxJ, "+1M", true, false);
                break;
            case JokerId::J_RideTheBus:
                if (hasScoringFace) {
                    if (j.bonusMult > 0) emitJokerNotice(idxJ, "Reset!", true, false);
                    j.bonusMult = 0;
                } else {
                    j.bonusMult += 1;
                    emitJokerNotice(idxJ, "+1M", true, false);
                }
                break;
            case JokerId::J_Runner:
                if (handContainsStraight(eval.type)) {
                    j.bonusChips += 15;
                    emitJokerNotice(idxJ, "+15C", false, false);
                }
                break;
            case JokerId::J_Square:
                if (lastPlayed_.size() == 4) {
                    j.bonusChips += 4;
                    emitJokerNotice(idxJ, "+4C", false, false);
                }
                break;
            case JokerId::J_Trousers:
                if (handContainsTwoPair(eval.type)) {
                    j.bonusMult += 2;
                    emitJokerNotice(idxJ, "+2M", true, false);
                }
                break;
            case JokerId::J_Wee:
                if (scoredTwos > 0) {
                    j.bonusChips += 8 * scoredTwos;
                    emitJokerNotice(idxJ, "+" + std::to_string(8 * scoredTwos) + "C", false, false);
                }
                break;
            case JokerId::J_Obelisk:
                if (isMostPlayed) {
                    if (j.xMultHundredths > 100) emitJokerNotice(idxJ, "Reset!", true, false);
                    j.xMultHundredths = 100;
                } else {
                    j.xMultHundredths += 20;
                    emitJokerNotice(idxJ, "+X0.2", true, false);
                }
                break;
            case JokerId::J_MidasMask: {
                const bool pareidolia = ownsJoker(JokerId::J_Pareidolia);
                int turned = 0;
                for (int idx : eval.scoringIndices) {
                    Card& c = lastPlayed_[idx];
                    if (c.debuffed || c.enhancement == Enhancement::Stone) continue;
                    if (pareidolia || c.isFaceCard()) {
                        c.enhancement = Enhancement::Gold;
                        for (Card& dc : fullDeck_) {
                            if (dc.id == c.id) {
                                dc.enhancement = Enhancement::Gold;
                                break;
                            }
                        }
                        ++turned;
                    }
                }
                if (turned > 0) emitJokerNotice(idxJ, "Gold!", false, true);
                break;
            }
            case JokerId::J_Vampire: {
                int drained = 0;
                for (int idx : eval.scoringIndices) {
                    Card& c = lastPlayed_[idx];
                    if (c.debuffed || c.enhancement == Enhancement::None) continue;
                    c.enhancement = Enhancement::None;
                    for (Card& dc : fullDeck_) {
                        if (dc.id == c.id) {
                            dc.enhancement = Enhancement::None;
                            break;
                        }
                    }
                    j.xMultHundredths += 10;
                    ++drained;
                }
                if (drained > 0) emitJokerNotice(idxJ, "+X0." + std::to_string(drained), true, false);
                break;
            }
            case JokerId::J_Hiker: {
                int hiked = 0;
                for (int idx : eval.scoringIndices) {
                    Card& c = lastPlayed_[idx];
                    if (c.debuffed) continue;
                    c.bonusChips += 5;
                    for (Card& dc : fullDeck_) {
                        if (dc.id == c.id) {
                            dc.bonusChips += 5;
                            break;
                        }
                    }
                    ++hiked;
                }
                if (hiked > 0) emitJokerNotice(idxJ, "+5C", false, false);
                break;
            }
            default:
                break;
        }
    }
}

void GameState::applyPostScoringJokerUpdates(HandType playedType) {
    if (playedType != HandType::None && playedType != HandType::Count) {
        const HandType key = (playedType == HandType::RoyalFlush) ? HandType::StraightFlush : playedType;
        handsPlayedThisRoundMask_ |= static_cast<uint16_t>(1u << static_cast<size_t>(key));
    }

    for (size_t i = 0; i < jokers_.size(); ) {
        auto& j = jokers_[i];
        if (!isJokerActiveAt(static_cast<int>(i))) {
            ++i;
            continue;
        }
        bool destroy = false;
        if (j.id == JokerId::J_LoyaltyCard) {
            if (j.counter <= 0) j.counter = 5;
            else --j.counter;
        } else if (j.id == JokerId::J_IceCream) {
            j.bonusChips -= 5;
            if (j.bonusChips <= 0) {
                destroy = true;
                lastMessage_ = "Ice Cream melted!";
            }
        } else if (j.id == JokerId::J_Selzer) {
            --j.counter;
            if (j.counter <= 0) {
                destroy = true;
                lastMessage_ = "Seltzer finished!";
            }
        }
        if (destroy) {
            jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(i));
            adjustDisabledJokerOnErase(static_cast<int>(i));
        } else {
            ++i;
        }
    }
}

void GameState::applyEndOfRoundJokerUpdates() {
    const int giftCount = countOwnedJokers(JokerId::J_Gift);
    if (giftCount > 0) {
        for (auto& j : jokers_) {
            j.extraSellValue += giftCount;
        }
    }

    const int oopsCount = countOwnedJokers(JokerId::J_Oops);
    const int probMult = 1 << std::min(oopsCount, 10);

    for (size_t i = 0; i < jokers_.size(); ) {
        auto& j = jokers_[i];
        const bool wasPerished = j.isPerished();
        if (j.perishableRounds > 0) {
            --j.perishableRounds;
        }
        if (wasPerished) {
            ++i;
            continue;
        }
        bool destroy = false;

        switch (j.id) {
            case JokerId::J_Egg:
                j.extraSellValue += 3;
                break;
            case JokerId::J_Rocket:
                if (blindType_ == BlindType::Boss) j.counter += 2;
                break;
            case JokerId::J_Campfire:
                if (blindType_ == BlindType::Boss) j.xMultHundredths = 100;
                break;
            case JokerId::J_HitTheRoad:
                j.xMultHundredths = 100;
                break;
            case JokerId::J_Invisible:
                ++j.counter;
                break;
            case JokerId::J_Popcorn:
                j.bonusMult -= 4;
                if (j.bonusMult <= 0) {
                    destroy = true;
                    lastMessage_ = "Popcorn eaten!";
                }
                break;
            case JokerId::J_TurtleBean:
                --j.counter;
                if (j.counter <= 0) {
                    destroy = true;
                    lastMessage_ = "Turtle Bean eaten!";
                }
                break;
            case JokerId::J_GrosMichel: {
                std::uniform_int_distribution<int> dist(1, 6);
                if (dist(rng_) <= probMult) {
                    destroy = true;
                    grosMichelExtinct_ = true;
                    lastMessage_ = "Gros Michel extinct!";
                }
                break;
            }
            case JokerId::J_Cavendish: {
                std::uniform_int_distribution<int> dist(1, 1000);
                if (dist(rng_) <= probMult) {
                    destroy = true;
                    lastMessage_ = "Cavendish extinct!";
                }
                break;
            }
            default:
                break;
        }

        if (destroy) {
            jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(i));
            adjustDisabledJokerOnErase(static_cast<int>(i));
        } else {
            ++i;
        }
    }
}

void GameState::notifyPlanetUsed(ConsumableId planetId) {
    const int idx = static_cast<int>(planetId) - planetStartIndex();
    if (idx >= 0 && idx < 32) {
        uniquePlanetsUsedMask_ |= (1u << idx);
    }
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (jokers_[i].isPerished()) continue;
        if (jokers_[i].id == JokerId::J_Constellation) {
            jokers_[i].xMultHundredths += 10;
            emitJokerNotice(i, "+X0.1", true, false);
        }
    }
}

void GameState::notifyCardSold(int excludeJokerIdx) {
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (i == excludeJokerIdx || jokers_[i].isPerished()) continue;
        if (jokers_[i].id == JokerId::J_Campfire) {
            jokers_[i].xMultHundredths += 25;
            emitJokerNotice(i, "+X0.25", true, false);
        }
    }
}

ScoreBreakdown GameState::previewSelectedScore() const {
    std::vector<Card> selected;
    std::vector<Card> held;
    selected.reserve(kMaxSelectedCards);
    held.reserve(hand_.size());
    for (const Card& c : hand_) {
        if (c.selected) selected.push_back(c);
        else held.push_back(c);
    }
    const HandEvaluation eval = evaluateHand(selected, extractHandEvalRules(jokers_, disabledJokerIndex_));
    JokerScoringContext ctx = buildJokerScoringContext(eval.type, true, &held);
    ctx.playedCards = &selected;
    return calculateHandScore(selected, handLevels_, jokers_,
                              std::max(0, handsLeft_ - 1), discardsLeft_, &ctx);
}

bool GameState::canPlay() const {
    if (phase_ != GamePhase::Playing || handsLeft_ <= 0) return false;
    if (blindInfo_.bossEffect == BossEffect::ThePsychic) {
        return selectedCount() == 5;
    }
    return selectedCount() > 0;
}

bool GameState::canDiscard() const {
    return phase_ == GamePhase::Playing && discardsLeft_ > 0 && selectedCount() > 0;
}

ScoreBreakdown GameState::playSelectedHand() {
    if (!canPlay()) {
        return ScoreBreakdown{};
    }

    lastPlayed_.clear();
    std::vector<Card> remaining;
    remaining.reserve(hand_.size());
    for (Card& c : hand_) {
        if (c.selected) {
            c.selected = false;
            c.faceDown = false;
            lastPlayed_.push_back(c);
        } else {
            remaining.push_back(c);
        }
    }
    hand_ = std::move(remaining);

    const int handsAfter = handsLeft_ - 1;
    const HandEvaluation preEval = evaluateHand(lastPlayed_, extractHandEvalRules(jokers_, disabledJokerIndex_));
    const HandType handKey = (preEval.type == HandType::RoyalFlush) ? HandType::StraightFlush : preEval.type;
    const size_t handKeyIdx = static_cast<size_t>(handKey);
    const int probMult = 1 << std::min(countOwnedJokers(JokerId::J_Oops), 10);

    // DNA: if first hand of round has only 1 card, add a permanent copy to deck and draw it to hand (Blueprint/Brainstorm compatible)
    if (handsPlayedThisRoundCount_ == 0 && lastPlayed_.size() == 1) {
        const int dnaCount = countEffectiveJokers(JokerId::J_Dna);
        for (int d = 0; d < dnaCount; ++d) {
            Card copy = lastPlayed_[0];
            copy.id = 0; // Assign new unique ID
            copy.selected = false;
            addCardToDeck(copy, false);
            Card inHand = fullDeck_.back();
            inHand.selected = false;
            inHand.debuffed = isCardDebuffedByBlind(inHand, blindInfo_, ownsJoker(JokerId::J_Pareidolia), ownsJoker(JokerId::J_Smeared));
            hand_.push_back(inHand);
        }
        if (dnaCount > 0) {
            for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                const int tgt = resolveEffectiveJokerIndex(i);
                if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Dna) emitJokerNotice(i, "Copied!", false, false);
            }
        }
    }

    // Sixth Sense: if first hand of round is a single 6, destroy it and create a Spectral card
    if (handsPlayedThisRoundCount_ == 0 && lastPlayed_.size() == 1 &&
        lastPlayed_[0].enhancement != Enhancement::Stone &&
        lastPlayed_[0].rank == Rank::Six && ownsJoker(JokerId::J_SixthSense)) {
        destroyCardFromDeck(lastPlayed_[0].id);
        addConsumable(rollRandomSpectral(false));
        for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
            if (isJokerActiveAt(i) && jokers_[i].id == JokerId::J_SixthSense) emitJokerNotice(i, "+Spectr", false, true);
        }
    }

    // Seance: if poker hand is a Straight Flush, create a random Spectral card (Blueprint/Brainstorm compatible)
    if (preEval.type == HandType::StraightFlush || preEval.type == HandType::RoyalFlush) {
        const int seanceCount = countEffectiveJokers(JokerId::J_Seance);
        int made = 0;
        for (int k = 0; k < seanceCount; ++k) {
            if (addConsumable(rollRandomSpectral(false))) ++made;
        }
        if (made > 0) {
            for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                const int tgt = resolveEffectiveJokerIndex(i);
                if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Seance) emitJokerNotice(i, "+Spectr", false, true);
            }
        }
    }

    // Space Joker: 1 in 4 chance (scaled by Oops! All 6s) to upgrade played poker hand level (Blueprint/Brainstorm compatible)
    const int spaceCount = countEffectiveJokers(JokerId::J_Space);
    if (spaceCount > 0 && preEval.type != HandType::None) {
        std::uniform_int_distribution<int> spaceRoll(1, 4);
        int procs = 0;
        for (int s = 0; s < spaceCount; ++s) {
            if (spaceRoll(rng_) <= probMult) {
                upgradeHandLevel(preEval.type, 1);
                ++procs;
            }
        }
        if (procs > 0) {
            for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                const int tgt = resolveEffectiveJokerIndex(i);
                if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Space) emitJokerNotice(i, "Lvl Up!", false, false);
            }
        }
    }

    // Vagabond: create a Tarot card if hand is played with $4 or less (Blueprint/Brainstorm compatible)
    if (money_ <= 4) {
        const int vagabonds = countEffectiveJokers(JokerId::J_Vagabond);
        int made = 0;
        for (int v = 0; v < vagabonds && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++v) {
            pushConsumable(rollRandomTarot(), false);
            ++made;
        }
        if (made > 0) {
            for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                const int tgt = resolveEffectiveJokerIndex(i);
                if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Vagabond) emitJokerNotice(i, "+Tarot", false, true);
            }
        }
    }

    // To Do List: earn $4 if played poker hand matches target (Blueprint/Brainstorm compatible)
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        const int tgt = resolveEffectiveJokerIndex(i);
        if (tgt >= 0 && jokers_[tgt].id == JokerId::J_TodoList && preEval.type != HandType::None &&
            static_cast<int32_t>(handKey) == jokers_[tgt].targetSuitOrRank) {
            money_ += 4;
            emitJokerNotice(i, "+$4", false, true);
        }
    }

    // Superposition: create a Tarot card if poker hand contains an Ace and a Straight (Blueprint/Brainstorm compatible)
    if (handContainsStraight(preEval.type)) {
        const int supCount = countEffectiveJokers(JokerId::J_Superposition);
        if (supCount > 0) {
            bool hasAce = false;
            for (int idx : preEval.scoringIndices) {
                if (lastPlayed_[idx].enhancement != Enhancement::Stone && lastPlayed_[idx].rank == Rank::Ace) {
                    hasAce = true;
                    break;
                }
            }
            if (hasAce) {
                int made = 0;
                for (int s = 0; s < supCount && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++s) {
                    pushConsumable(rollRandomTarot(), false);
                    ++made;
                }
                if (made > 0) {
                    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                        const int tgt = resolveEffectiveJokerIndex(i);
                        if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Superposition) emitJokerNotice(i, "+Tarot", false, true);
                    }
                }
            }
        }
    }

    // Track played card IDs for The Pillar
    for (const Card& c : lastPlayed_) {
        if (!isCardPlayedThisAnte(c.id)) {
            playedCardIdsThisAnte_.push_back(c.id);
        }
    }

    bool bossTriggered = false;
    bool handBlockedByBoss = false;

    // The Eye: no repeat hand types this round
    if (blindInfo_.bossEffect == BossEffect::TheEye && preEval.type != HandType::None) {
        if ((handsPlayedThisRoundMask_ & (1u << handKeyIdx)) != 0) {
            handBlockedByBoss = true;
            bossTriggered = true;
            lastMessage_ = "The Eye: repeat hand not allowed!";
        }
    }

    // The Mouth: play only 1 hand type this round
    if (blindInfo_.bossEffect == BossEffect::TheMouth && preEval.type != HandType::None) {
        if (mouthLockedHand_ == HandType::None) {
            mouthLockedHand_ = handKey;
        } else if (mouthLockedHand_ != handKey) {
            handBlockedByBoss = true;
            bossTriggered = true;
            lastMessage_ = "The Mouth: only 1 hand type allowed!";
        }
    }

    // The Ox: playing most played hand sets money to $0
    if (blindInfo_.bossEffect == BossEffect::TheOx && preEval.type != HandType::None) {
        int maxPlayed = 0;
        for (size_t t = 1; t < static_cast<size_t>(HandType::Count); ++t) {
            if (t == static_cast<size_t>(HandType::RoyalFlush)) continue;
            if (handLevels_[t].timesPlayed > maxPlayed) maxPlayed = handLevels_[t].timesPlayed;
        }
        if (maxPlayed > 0 && handLevels_[handKeyIdx].timesPlayed >= maxPlayed) {
            money_ = 0;
            bossTriggered = true;
            lastMessage_ = "The Ox: money set to $0!";
        }
    }

    // The Arm: decrease level of played poker hand (min 1)
    if (blindInfo_.bossEffect == BossEffect::TheArm && preEval.type != HandType::None) {
        if (handLevels_[handKeyIdx].level > 1) {
            handLevels_[handKeyIdx].level -= 1;
            bossTriggered = true;
        }
    }

    // The Tooth: lose $1 per card played
    if (blindInfo_.bossEffect == BossEffect::TheTooth) {
        money_ -= static_cast<int>(lastPlayed_.size());
        bossTriggered = true;
    }

    if (blindInfo_.bossEffect == BossEffect::TheFlint) {
        bossTriggered = true;
    }

    for (int idx : preEval.scoringIndices) {
        if (lastPlayed_[idx].debuffed) {
            bossTriggered = true;
            break;
        }
    }

    ScoreBreakdown breakdown{};
    if (handBlockedByBoss) {
        breakdown.eval = preEval;
        breakdown.totalScore = 0;
        lastBreakdown_ = breakdown;
    } else {
        applyPreScoringJokerScaling(preEval);

        // 8 Ball: 1 in 4 chance (scaled by Oops! All 6s) for each played 8 to create a Tarot card (Blueprint/Brainstorm compatible)
        const int eightBalls = countEffectiveJokers(JokerId::J_8Ball);
        if (eightBalls > 0) {
            std::uniform_int_distribution<int> ballRoll(1, 4);
            int made = 0;
            for (int idx : preEval.scoringIndices) {
                const Card& c = lastPlayed_[idx];
                if (!c.debuffed && c.enhancement != Enhancement::Stone && c.rank == Rank::Eight) {
                    for (int b = 0; b < eightBalls && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++b) {
                        if (ballRoll(rng_) <= probMult) {
                            pushConsumable(rollRandomTarot(), false);
                            ++made;
                        }
                    }
                }
            }
            if (made > 0) {
                for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                    const int tgt = resolveEffectiveJokerIndex(i);
                    if (tgt >= 0 && jokers_[tgt].id == JokerId::J_8Ball) emitJokerNotice(i, "+Tarot", false, true);
                }
            }
        }

        int scoringMoney = 0;
        int luckyTriggers = 0;
        JokerScoringContext ctx = buildJokerScoringContext(preEval.type, false, &hand_);
        ctx.playedCards = &lastPlayed_;
        ctx.rng = &rng_;
        ctx.probMult = probMult;
        ctx.outMoneyEarned = &scoringMoney;
        ctx.outLuckyTriggers = &luckyTriggers;

        breakdown = calculateHandScore(lastPlayed_, handLevels_, jokers_,
                                       handsAfter, discardsLeft_, &ctx);
        lastBreakdown_ = breakdown;

        money_ += scoringMoney;
        for (int lt = 0; lt < luckyTriggers; ++lt) {
            notifyLuckyCardTriggered();
        }

        // Reserved Parking: each face card held in hand has a 1-in-2 chance (scaled by Oops! All 6s) per held trigger to give $1 (Blueprint/Brainstorm compatible)
        const int parkingCount = countEffectiveJokers(JokerId::J_ReservedParking);
        if (parkingCount > 0 && !hand_.empty()) {
            const bool pareidolia = ownsJoker(JokerId::J_Pareidolia);
            const int baseHeldTriggers = 1 + countHeldCardRetriggers(jokers_, disabledJokerIndex_);
            std::uniform_int_distribution<int> coin(1, 2);
            int gained = 0;
            for (const Card& hc : hand_) {
                if (hc.debuffed || hc.enhancement == Enhancement::Stone) continue;
                if (!pareidolia && !hc.isFaceCard()) continue;
                const int heldTriggers = baseHeldTriggers + (hc.seal == Seal::Red ? 1 : 0);
                for (int t = 0; t < heldTriggers; ++t) {
                    for (int p = 0; p < parkingCount; ++p) {
                        if (coin(rng_) <= probMult) {
                            money_ += 1;
                            ++gained;
                        }
                    }
                }
            }
            if (gained > 0) {
                for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                    const int tgt = resolveEffectiveJokerIndex(i);
                    if (tgt >= 0 && jokers_[tgt].id == JokerId::J_ReservedParking) {
                        emitJokerNotice(i, "+$" + std::to_string(gained), false, true);
                        break;
                    }
                }
            }
        }
    }

    if (breakdown.eval.type != HandType::None) {
        handLevels_[handKeyIdx].timesPlayed++;
    }

    applyPostScoringJokerUpdates(breakdown.eval.type);

    roundScore_ += breakdown.totalScore;
    --handsLeft_;
    ++handsPlayedThisRoundCount_;

    // Glass cards have a 1-in-4 chance (scaled by Oops! All 6s) to shatter after scoring
    std::vector<int> shatteredGlassIds;
    if (!handBlockedByBoss) {
        const int probMult = 1 << std::min(countOwnedJokers(JokerId::J_Oops), 10);
        std::uniform_int_distribution<int> shatterRoll(1, 4);
        for (int idx : breakdown.eval.scoringIndices) {
            const Card& c = lastPlayed_[idx];
            if (!c.debuffed && c.enhancement == Enhancement::Glass && shatterRoll(rng_) <= probMult) {
                shatteredGlassIds.push_back(c.id);
            }
        }
    }

    // Double or Nothing: played cards become permanently debuffed
    if (challenge_ == ChallengeId::DoubleOrNothing) {
        for (Card& pc : lastPlayed_) {
            pc.debuffed = true;
            for (Card& fc : fullDeck_) {
                if (fc.id == pc.id) {
                    fc.debuffed = true;
                    break;
                }
            }
        }
    }

    discardPile_.insert(discardPile_.end(), lastPlayed_.begin(), lastPlayed_.end());
    for (int gid : shatteredGlassIds) {
        destroyCardFromDeck(gid);
        lastMessage_ = "Glass card shattered!";
    }

    // Matador: earn $8 if played hand triggered the Boss Blind ability (Blueprint/Brainstorm compatible)
    if (bossTriggered) {
        const int matadors = countEffectiveJokers(JokerId::J_Matador);
        if (matadors > 0) {
            money_ += 8 * matadors;
            for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                const int tgt = resolveEffectiveJokerIndex(i);
                if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Matador) emitJokerNotice(i, "+$8", false, true);
            }
        }
    }

    if (roundScore_ >= blindInfo_.targetScore) {
        if (ante_ >= 8 && blindType_ == BlindType::Boss && !endlessMode_) {
            phase_ = GamePhase::Victory;
        } else {
            phase_ = GamePhase::RoundWon;
        }
        int ninesInDeck = 0;
        for (const Card& c : fullDeck_) {
            if (c.enhancement != Enhancement::Stone && c.rank == Rank::Nine) ++ninesInDeck;
        }
        int uniquePlanets = 0;
        for (uint32_t mask = uniquePlanetsUsedMask_; mask != 0; mask >>= 1) {
            uniquePlanets += static_cast<int>(mask & 1u);
        }

        lastPayoutLines_.clear();
        auto addLine = [&](const std::string& label, int amount) {
            if (amount != 0) lastPayoutLines_.push_back(PayoutLine{label, amount});
        };
        int jokerMoney = 0;
        int rentalCount = 0;
        for (const auto& j : jokers_) {
            if (j.rental) ++rentalCount;
            if (j.isPerished()) continue;
            int gain = 0;
            if (j.id == JokerId::J_Golden) gain = 4;
            else if (j.id == JokerId::J_Cloud9) gain = ninesInDeck;
            else if (j.id == JokerId::J_Rocket) gain = std::max(1, static_cast<int>(j.counter));
            else if (j.id == JokerId::J_DelayedGrat && discardsUsedThisRound_ == 0) gain = discardsLeft_ * 2;
            else if (j.id == JokerId::J_Satellite) gain = uniquePlanets;
            if (gain != 0) {
                jokerMoney += gain;
                addLine(getJokerDef(j.id).name, gain);
            }
        }
        if (rentalCount > 0) {
            const int rentalCost = -3 * rentalCount;
            jokerMoney += rentalCost;
            addLine(rentalCount > 1 ? ("Rental Jokers x" + std::to_string(rentalCount))
                                    : std::string("Rental Joker"),
                    rentalCost);
        }
        // Gold cards held in hand at end of round earn $3 each (retriggered by Mime & Red Seal)
        // Blue Seal cards held in hand at end of round create the Planet for the final played hand
        const int baseHeldTriggers = 1 + countHeldCardRetriggers(jokers_);
        int goldCardMoney = 0;
        for (const Card& hc : hand_) {
            if (hc.debuffed) continue;
            const int heldTriggers = baseHeldTriggers + (hc.seal == Seal::Red ? 1 : 0);
            if (hc.enhancement == Enhancement::Gold) {
                goldCardMoney += 3 * heldTriggers;
            }
            if (hc.seal == Seal::Blue && breakdown.eval.type != HandType::None) {
                const ConsumableId pid = planetForHandType(breakdown.eval.type);
                for (int t = 0; t < baseHeldTriggers; ++t) {
                    if (static_cast<int>(consumables_.size()) < maxConsumableSlots()) {
                        pushConsumable(pid, false);
                    }
                }
            }
        }
        jokerMoney += goldCardMoney;
        addLine("Gold Cards held", goldCardMoney);
        // Investment Tag: +$25 after defeating Boss Blind (each tag pays separately)
        if (blindType_ == BlindType::Boss) {
            int investCount = 0;
            for (auto it = pendingTags_.begin(); it != pendingTags_.end();) {
                if (*it == SkipTagId::Investment) {
                    ++investCount;
                    it = pendingTags_.erase(it);
                } else {
                    ++it;
                }
            }
            if (investCount > 0) {
                jokerMoney += 25 * investCount;
                addLine(investCount > 1 ? ("Investment Tag x" + std::to_string(investCount))
                                        : std::string("Investment Tag"),
                        25 * investCount);
            }
        }
        // Typecast: after defeating Ante 4 Boss, all Jokers become Eternal
        if (challenge_ == ChallengeId::Typecast && ante_ == 4 && blindType_ == BlindType::Boss) {
            for (auto& j : jokers_) j.eternal = true;
            lastMessage_ = "Typecast: all Jokers are now Eternal!";
        }
        // Anaglyph Deck: gain a Double Tag after defeating each Boss Blind
        if (deckType_ == DeckType::Anaglyph && blindType_ == BlindType::Boss) {
            if (pendingTags_.size() < 12) {
                pendingTags_.push_back(SkipTagId::Double);
            }
        }
        std::vector<PayoutLine> headLines;
        if (blindInfo_.rewardMoney != 0) headLines.push_back(PayoutLine{"Blind Reward", blindInfo_.rewardMoney});
        if (deckType_ == DeckType::Green) {
            if (handsLeft_ > 0) headLines.push_back(PayoutLine{std::to_string(handsLeft_) + " Hands left ($2 each)", handsLeft_ * 2});
            if (discardsLeft_ > 0) headLines.push_back(PayoutLine{std::to_string(discardsLeft_) + " Discards left ($1 each)", discardsLeft_});
            lastPayout_ = blindInfo_.rewardMoney + handsLeft_ * 2 + discardsLeft_ + jokerMoney;
        } else {
            int interestCap = 5;
            if (ownsVoucher(VoucherId::MoneyTree)) interestCap = 20;
            else if (ownsVoucher(VoucherId::SeedMoney)) interestCap = 10;
            const int baseInterest = (challenge_ == ChallengeId::TheOmelette)
                                         ? 0
                                         : std::min(interestCap, std::max(0, money_) / 5);
            const int interest = baseInterest * (1 + countOwnedJokers(JokerId::J_ToTheMoon));
            if (handsLeft_ > 0) headLines.push_back(PayoutLine{std::to_string(handsLeft_) + " Hands left ($1 each)", handsLeft_});
            if (interest > 0) {
                headLines.push_back(PayoutLine{"Interest ($1 per $5, max $" + std::to_string(interestCap) + ")", interest});
            }
            lastPayout_ = blindInfo_.rewardMoney + handsLeft_ + interest + jokerMoney;
        }
        lastPayoutLines_.insert(lastPayoutLines_.begin(), headLines.begin(), headLines.end());
        money_ += lastPayout_;
        applyEndOfRoundJokerUpdates();
    } else if (handsLeft_ <= 0) {
        // Mr. Bones: prevents Death if chips scored are at least 25% of required chips (self-destructs)
        bool savedByBones = false;
        if (roundScore_ * 4 >= blindInfo_.targetScore) {
            for (size_t i = 0; i < jokers_.size(); ++i) {
                if (!jokers_[i].isPerished() && jokers_[i].id == JokerId::J_MrBones) {
                    jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(i));
                    adjustDisabledJokerOnErase(static_cast<int>(i));
                    savedByBones = true;
                    break;
                }
            }
        }
        if (savedByBones) {
            phase_ = GamePhase::RoundWon;
            int rentalCount = 0;
            for (const auto& j : jokers_) if (j.rental) ++rentalCount;
            lastPayout_ = blindInfo_.rewardMoney - 3 * rentalCount;
            lastPayoutLines_.clear();
            if (blindInfo_.rewardMoney != 0) lastPayoutLines_.push_back(PayoutLine{"Blind Reward (Saved by Mr. Bones)", blindInfo_.rewardMoney});
            if (rentalCount > 0) {
                lastPayoutLines_.push_back(PayoutLine{
                    rentalCount > 1 ? ("Rental Jokers x" + std::to_string(rentalCount)) : std::string("Rental Joker"),
                    -3 * rentalCount
                });
            }
            money_ += lastPayout_;
            lastMessage_ = "Saved by Mr. Bones!";
            applyEndOfRoundJokerUpdates();
        } else {
            phase_ = GamePhase::GameOver;
        }
    } else {
        // The Hook: discard up to 2 random cards from hand after playing
        if (blindInfo_.bossEffect == BossEffect::TheHook) {
            for (int k = 0; k < 2 && !hand_.empty(); ++k) {
                std::uniform_int_distribution<size_t> dist(0, hand_.size() - 1);
                size_t ridx = dist(rng_);
                discardPile_.push_back(hand_[ridx]);
                hand_.erase(hand_.begin() + static_cast<std::ptrdiff_t>(ridx));
            }
        }
        if (blindInfo_.bossEffect == BossEffect::TheSerpent) {
            drawFixedCards(3);
        } else {
            drawUpToHandSize();
        }
        sortHand(sortMode_);
        refreshCeruleanBellSelection();
        rollCrimsonHeartDisabledJoker();
    }

    return breakdown;
}

bool GameState::discardSelectedHand() {
    if (!canDiscard()) {
        return false;
    }

    std::vector<Card> discarded;
    std::vector<Card> remaining;
    remaining.reserve(hand_.size());
    for (Card& c : hand_) {
        if (c.selected) {
            c.selected = false;
            discarded.push_back(c);
            discardPile_.push_back(c);
        } else {
            remaining.push_back(c);
        }
    }
    const bool isFirstDiscard = (discardsUsedThisRound_ == 0);
    hand_ = std::move(remaining);
    --discardsLeft_;
    ++discardsUsedThisRound_;
    if (challenge_ == ChallengeId::GoldenNeedle) {
        money_ -= 1;
    }

    // Burnt Joker: upgrade level of the first discarded poker hand each round (Blueprint/Brainstorm compatible)
    if (isFirstDiscard) {
        const int burntCount = countEffectiveJokers(JokerId::J_Burnt);
        if (burntCount > 0) {
            const HandEvaluation discEval = evaluateHand(discarded, extractHandEvalRules(jokers_, disabledJokerIndex_));
            if (discEval.type != HandType::None) {
                upgradeHandLevel(discEval.type, burntCount);
                for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                    const int tgt = resolveEffectiveJokerIndex(i);
                    if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Burnt) emitJokerNotice(i, "Lvl Up!", false, false);
                }
            }
        }
    }

    // Trading Card: if first discard of round has only 1 card, destroy it and earn $3
    if (isFirstDiscard && discarded.size() == 1 && ownsJoker(JokerId::J_Trading)) {
        destroyCardFromDeck(discarded[0].id);
        const int tc = countOwnedJokers(JokerId::J_Trading);
        money_ += 3 * tc;
        for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
            if (isJokerActiveAt(i) && jokers_[i].id == JokerId::J_Trading) emitJokerNotice(i, "+$3", false, true);
        }
    }

    // Faceless Joker: earn $5 if 3 or more face cards are discarded at the same time (Blueprint/Brainstorm compatible)
    const int facelessCount = countEffectiveJokers(JokerId::J_Faceless);
    if (facelessCount > 0) {
        const bool pareidolia = ownsJoker(JokerId::J_Pareidolia);
        int faceDiscarded = 0;
        for (const Card& dc : discarded) {
            if (dc.enhancement != Enhancement::Stone && (pareidolia || dc.isFaceCard())) {
                ++faceDiscarded;
            }
        }
        if (faceDiscarded >= 3) {
            money_ += 5 * facelessCount;
            for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                const int tgt = resolveEffectiveJokerIndex(i);
                if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Faceless) emitJokerNotice(i, "+$5", false, true);
            }
        }
    }

    // Mail-In Rebate: earn $5 for each discarded card matching target rank (Blueprint/Brainstorm compatible)
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        const int tgt = resolveEffectiveJokerIndex(i);
        if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Mail) {
            int gained = 0;
            for (const Card& dc : discarded) {
                if (dc.enhancement != Enhancement::Stone && static_cast<int32_t>(dc.rank) == jokers_[tgt].targetSuitOrRank) {
                    money_ += 5;
                    gained += 5;
                }
            }
            if (gained > 0) emitJokerNotice(i, "+$" + std::to_string(gained), false, true);
        }
    }

    // Purple Seal: create a random Tarot card when discarded (must have room)
    for (const Card& dc : discarded) {
        if (!dc.debuffed && dc.seal == Seal::Purple &&
            static_cast<int>(consumables_.size()) < maxConsumableSlots()) {
            pushConsumable(rollRandomTarot(), false);
        }
    }

    // Update discard-triggered scaling/decaying Jokers
    const int discardedCount = static_cast<int>(discarded.size());
    const bool smeared = ownsJoker(JokerId::J_Smeared);
    auto suitMatchSmeared = [&](Suit s, int targetSuit) -> bool {
        if (static_cast<int>(s) == targetSuit) return true;
        if (!smeared) return false;
        const bool sRed = (s == Suit::Hearts || s == Suit::Diamonds);
        const bool tRed = (targetSuit == static_cast<int>(Suit::Hearts) || targetSuit == static_cast<int>(Suit::Diamonds));
        return sRed == tRed;
    };
    for (size_t i = 0; i < jokers_.size(); ) {
        if (!isJokerActiveAt(static_cast<int>(i))) { ++i; continue; }
        auto& j = jokers_[i];
        bool destroy = false;
        switch (j.id) {
            case JokerId::J_GreenJoker:
                if (j.bonusMult > 0) {
                    j.bonusMult = std::max<int32_t>(0, j.bonusMult - 1);
                    emitJokerNotice(static_cast<int>(i), "-1M", true, false);
                }
                break;
            case JokerId::J_Ramen:
                j.xMultHundredths -= discardedCount;
                if (j.xMultHundredths <= 100) {
                    destroy = true;
                    lastMessage_ = "Ramen eaten!";
                    emitJokerNotice(static_cast<int>(i), "Eaten!", true, false);
                } else if (discardedCount > 0) {
                    emitJokerNotice(static_cast<int>(i), "-X0.0" + std::to_string(discardedCount), true, false);
                }
                break;
            case JokerId::J_Castle: {
                int addC = 0;
                for (const Card& dc : discarded) {
                    if (dc.enhancement != Enhancement::Stone &&
                        (dc.enhancement == Enhancement::Wild || suitMatchSmeared(dc.suit, j.targetSuitOrRank))) {
                        j.bonusChips += 3;
                        addC += 3;
                    }
                }
                if (addC > 0) emitJokerNotice(static_cast<int>(i), "+" + std::to_string(addC) + "C", false, false);
                break;
            }
            case JokerId::J_HitTheRoad: {
                int jacks = 0;
                for (const Card& dc : discarded) {
                    if (dc.enhancement != Enhancement::Stone && dc.rank == Rank::Jack) {
                        j.xMultHundredths += 50;
                        ++jacks;
                    }
                }
                if (jacks > 0) emitJokerNotice(static_cast<int>(i), "+X" + std::to_string(jacks * 5 / 10) + "." + std::to_string((jacks * 5) % 10), true, false);
                break;
            }
            case JokerId::J_Yorick: {
                int ups = 0;
                for (int k = 0; k < discardedCount; ++k) {
                    --j.counter;
                    if (j.counter <= 0) {
                        j.xMultHundredths += 100;
                        j.counter = 23;
                        ++ups;
                    }
                }
                if (ups > 0) emitJokerNotice(static_cast<int>(i), "+X" + std::to_string(ups), true, false);
                break;
            }
            default:
                break;
        }
        if (destroy) {
            jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(i));
            adjustDisabledJokerOnErase(static_cast<int>(i));
        } else {
            ++i;
        }
    }

    if (blindInfo_.bossEffect == BossEffect::TheSerpent) {
        drawFixedCards(3);
    } else {
        drawUpToHandSize();
    }
    sortHand(sortMode_);
    refreshCeruleanBellSelection();
    return true;
}

void GameState::upgradeHandLevel(HandType type, int delta) {
    if (type == HandType::None || type == HandType::Count) return;
    const HandType key = (type == HandType::RoyalFlush) ? HandType::StraightFlush : type;
    handLevels_[static_cast<size_t>(key)].level += delta;
}

int GameState::maxJokerSlots() const {
    if (challenge_ == ChallengeId::Jokerless) return 0;
    if (challenge_ == ChallengeId::Typecast && ante_ >= 5) return 0;
    int slots = kMaxJokers;
    if (challenge_ == ChallengeId::BlastOff) slots = 4;
    else if (challenge_ == ChallengeId::FiveCardDraw) slots = 7;
    else if (challenge_ == ChallengeId::Cruelty) slots = 3;
    if (deckType_ == DeckType::Black) slots += 1;
    else if (deckType_ == DeckType::Painted) slots -= 1;
    if (ownsVoucher(VoucherId::Antimatter)) slots += 1;
    for (const auto& j : jokers_) {
        if (j.edition == Edition::Negative) ++slots;
    }
    return std::max(1, slots);
}

bool GameState::packHasHand() const {
    if (phase_ != GamePhase::BoosterPack || hand_.empty()) return false;
    const BoosterPackFamily fam = getBoosterPackDef(activePackType_).family;
    return fam == BoosterPackFamily::Arcana || fam == BoosterPackFamily::Spectral;
}

void GameState::syncConsumableNegativeSize() {
    if (consumableNegative_.size() < consumables_.size()) {
        consumableNegative_.resize(consumables_.size(), 0);
    } else if (consumableNegative_.size() > consumables_.size()) {
        consumableNegative_.resize(consumables_.size());
    }
}

void GameState::pushConsumable(ConsumableId id, bool negative) {
    syncConsumableNegativeSize();
    consumables_.push_back(id);
    consumableNegative_.push_back(negative ? 1u : 0u);
}

void GameState::eraseConsumableAt(int idx) {
    syncConsumableNegativeSize();
    if (idx < 0 || idx >= static_cast<int>(consumables_.size())) return;
    consumables_.erase(consumables_.begin() + idx);
    consumableNegative_.erase(consumableNegative_.begin() + idx);
}

void GameState::adjustDisabledJokerOnErase(int erasedIdx) {
    if (disabledJokerIndex_ == erasedIdx) {
        disabledJokerIndex_ = -1;
    } else if (disabledJokerIndex_ > erasedIdx) {
        --disabledJokerIndex_;
    }
}

bool GameState::isCardPermanentlyDebuffed(const Card& c) const {
    if (blindInfo_.bossEffect == BossEffect::ThePillar && isCardPlayedThisAnte(c.id)) {
        return true;
    }
    if (challenge_ == ChallengeId::DoubleOrNothing) {
        for (const Card& dc : fullDeck_) {
            if (dc.id == c.id) return dc.debuffed;
        }
    }
    return false;
}

void GameState::refreshCardDebuff(Card& c) const {
    if (phase_ != GamePhase::Playing) {
        c.debuffed = false;
        return;
    }
    c.debuffed = isCardPermanentlyDebuffed(c) ||
                 isCardDebuffedByBlind(c, blindInfo_, ownsJoker(JokerId::J_Pareidolia), ownsJoker(JokerId::J_Smeared));
}

int GameState::maxConsumableSlots() const {
    int slots = kMaxConsumables;
    if (deckType_ == DeckType::Magic) slots += 1;
    else if (deckType_ == DeckType::Nebula) slots -= 1;
    if (ownsVoucher(VoucherId::CrystalBall)) slots += 1;
    slots = std::max(1, slots);
    for (uint8_t neg : consumableNegative_) {
        if (neg != 0) ++slots;
    }
    return slots;
}

bool GameState::addJoker(JokerId id, Edition edition) {
    const int baseMax = maxJokerSlots();
    if (baseMax <= 0) return false;
    const int effectiveMax = baseMax + (edition == Edition::Negative ? 1 : 0);
    if (static_cast<int>(jokers_.size()) >= effectiveMax) return false;
    JokerInstance ji{id, edition};
    if (id == JokerId::J_Ancient || id == JokerId::J_Castle) {
        ji.targetSuitOrRank = std::uniform_int_distribution<int>(0, 3)(rng_);
    } else if (id == JokerId::J_Mail) {
        ji.targetSuitOrRank = std::uniform_int_distribution<int>(0, 12)(rng_);
    } else if (id == JokerId::J_TodoList) {
        ji.targetSuitOrRank = std::uniform_int_distribution<int>(
            static_cast<int>(HandType::HighCard), static_cast<int>(HandType::StraightFlush))(rng_);
    } else if (id == JokerId::J_Idol && !fullDeck_.empty()) {
        const Card& dc = fullDeck_[std::uniform_int_distribution<size_t>(0, fullDeck_.size() - 1)(rng_)];
        ji.targetSuitOrRank = static_cast<int>(dc.suit) * 13 + static_cast<int>(dc.rank);
    }
    jokers_.push_back(ji);
    return true;
}

bool GameState::addConsumable(ConsumableId id) {
    if (static_cast<int>(consumables_.size()) >= maxConsumableSlots()) return false;
    pushConsumable(id, false);
    return true;
}

void GameState::addCardToDeck(Card card, bool alsoAddToDrawPile) {
    if (card.id <= 0) {
        card.id = nextCardId_++;
    } else if (card.id >= nextCardId_) {
        nextCardId_ = card.id + 1;
    }
    fullDeck_.push_back(card);
    if (alsoAddToDrawPile) {
        Card copy = card;
        copy.selected = false;
        copy.debuffed = isCardDebuffedByBlind(copy, blindInfo_);
        drawPile_.push_back(copy);
    }
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (jokers_[i].isPerished()) continue;
        if (jokers_[i].id == JokerId::J_Hologram) {
            jokers_[i].xMultHundredths += 25;
            emitJokerNotice(i, "+X0.25", true, false);
        }
    }
}

bool GameState::destroyCardFromDeck(int cardId) {
    bool found = false;
    Card destroyed{};
    for (auto it = fullDeck_.begin(); it != fullDeck_.end(); ++it) {
        if (it->id == cardId) {
            destroyed = *it;
            fullDeck_.erase(it);
            found = true;
            break;
        }
    }
    if (!found) return false;

    auto eraseById = [cardId](std::vector<Card>& pile) {
        pile.erase(std::remove_if(pile.begin(), pile.end(),
                                  [cardId](const Card& c) { return c.id == cardId; }),
                   pile.end());
    };
    eraseById(drawPile_);
    eraseById(hand_);
    eraseById(discardPile_);

    const bool isFace = (destroyed.enhancement != Enhancement::Stone &&
                         (ownsJoker(JokerId::J_Pareidolia) || destroyed.isFaceCard()));
    const bool isGlass = (destroyed.enhancement == Enhancement::Glass);
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (jokers_[i].isPerished()) continue;
        auto& j = jokers_[i];
        if (j.id == JokerId::J_Caino && isFace) {
            j.xMultHundredths += 100;
            emitJokerNotice(i, "+X1", true, false);
        } else if (j.id == JokerId::J_Glass && isGlass) {
            j.xMultHundredths += 75;
            emitJokerNotice(i, "+X0.75", true, false);
        }
    }
    return true;
}

void GameState::notifyBoosterPackSkipped() {
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (jokers_[i].isPerished()) continue;
        if (jokers_[i].id == JokerId::J_RedCard) {
            jokers_[i].bonusMult += 3;
            emitJokerNotice(i, "+3M", true, false);
        }
    }
}

void GameState::notifyLuckyCardTriggered() {
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (jokers_[i].isPerished()) continue;
        if (jokers_[i].id == JokerId::J_LuckyCat) {
            jokers_[i].xMultHundredths += 25;
            emitJokerNotice(i, "+X0.25", true, false);
        }
    }
}

void GameState::restoreFromSnapshot(const Snapshot& snap) {
    phase_ = snap.phase;
    deckType_ = snap.deckType;
    sortMode_ = snap.sortMode;
    ante_ = snap.ante;
    blindType_ = snap.blindType;
    roundNumber_ = snap.roundNumber;
    maxHands_ = snap.maxHands;
    maxDiscards_ = snap.maxDiscards;
    handSize_ = snap.handSize;
    handsLeft_ = snap.handsLeft;
    discardsLeft_ = snap.discardsLeft;
    roundScore_ = snap.roundScore;
    money_ = snap.money;
    lastPayout_ = snap.lastPayout;
    rerollCost_ = snap.rerollCost;
    handLevels_ = snap.handLevels;
    fullDeck_ = snap.fullDeck;
    drawPile_ = snap.drawPile;
    hand_ = snap.hand;
    discardPile_ = snap.discardPile;
    jokers_ = snap.jokers;
    consumables_ = snap.consumables;
    consumableNegative_ = snap.consumableNegative;
    syncConsumableNegativeSize();
    shopOffers_ = snap.shopOffers;
    grosMichelExtinct_ = snap.grosMichelExtinct;
    tarotsUsedThisRun_ = snap.tarotsUsedThisRun;
    blindsSkippedThisRun_ = snap.blindsSkippedThisRun;
    discardsUsedThisRound_ = snap.discardsUsedThisRound;
    uniquePlanetsUsedMask_ = snap.uniquePlanetsUsedMask;
    handsPlayedThisRoundMask_ = snap.handsPlayedThisRoundMask;
    hasLastUsedConsumable_ = snap.hasLastUsedConsumable;
    lastUsedConsumable_ = snap.lastUsedConsumable;
    currentAnteBoss_ = snap.currentAnteBoss;
    usedBossMask_ = snap.usedBossMask;
    mouthLockedHand_ = snap.mouthLockedHand;
    disabledJokerIndex_ = snap.disabledJokerIndex;
    forcedSelectedCardId_ = snap.forcedSelectedCardId;
    verdantLeafCleared_ = snap.verdantLeafCleared;
    playedCardIdsThisAnte_ = snap.playedCardIdsThisAnte;
    ownedVouchersMask_ = snap.ownedVouchersMask;
    hasShopVoucher_ = snap.hasShopVoucher;
    shopVoucherId_ = snap.shopVoucherId;
    shopVoucherSold_ = snap.shopVoucherSold;
    shopPacks_ = snap.shopPacks;
    smallBlindTag_ = snap.smallBlindTag;
    bigBlindTag_ = snap.bigBlindTag;
    pendingTags_ = snap.pendingTags;
    stake_ = snap.stake;
    challenge_ = snap.challenge;
    seed_ = snap.seed;
    seedText_ = snap.seedText.empty() ? formatSeedFromUint(snap.seed) : snap.seedText;
    endlessMode_ = snap.endlessMode;
    inflationExtraCost_ = snap.inflationExtraCost;
    roundBonusHandSize_ = snap.roundBonusHandSize;
    handsPlayedThisRoundCount_ = snap.handsPlayedThisRoundCount;
    freeRerollsLeft_ = snap.freeRerollsLeft;
    bossDisabledByLuchador_ = snap.bossDisabledByLuchador;
    isSeeded_ = snap.isSeeded;
    packReturnPhase_ = snap.packReturnPhase;
    skippedBlindsMask_ = snap.skippedBlindsMask;

    // Re-seed PRNG deterministically from run seed + progression so resumed runs aren't identical
    rng_.seed(seed_ ^ (static_cast<uint32_t>(roundNumber_) * 2654435761u) ^
              (static_cast<uint32_t>(handsLeft_) * 40503u) ^
              (static_cast<uint32_t>(discardsLeft_) * 12289u) ^
              static_cast<uint32_t>(roundScore_ & 0xFFFFFFFFu));

    pendingPackQueue_.clear();
    packChoices_.clear();
    packPicksRemaining_ = 0;
    lastPickUsedConsumable_ = false;
    if (phase_ == GamePhase::BoosterPack) {
        phase_ = (packReturnPhase_ == GamePhase::BlindSelect) ? GamePhase::BlindSelect : GamePhase::Shop;
        hand_.clear();
        discardPile_.clear();
        drawPile_ = fullDeck_;
    }
    if (phase_ == GamePhase::Shop && shopPacks_.empty()) {
        populateShopPacks();
    }
    nextCardId_ = 1;
    for (const Card& c : fullDeck_) {
        if (c.id >= nextCardId_) nextCardId_ = c.id + 1;
    }
    lastPlayed_.clear();
    lastBreakdown_ = ScoreBreakdown{};
    lastMessage_.clear();
    blindInfo_ = (blindType_ == BlindType::Boss)
        ? createBlindInfo(ante_, blindType_, currentAnteBoss_, static_cast<int>(stake_))
        : createBlindInfo(ante_, blindType_, static_cast<int>(stake_));
    if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
    if (challenge_ == ChallengeId::TheOmelette || challenge_ == ChallengeId::MadWorld ||
        (challenge_ == ChallengeId::Cruelty && blindType_ != BlindType::Boss)) {
        blindInfo_.rewardMoney = 0;
    }
    if (ownsJoker(JokerId::J_Chicot) && blindInfo_.bossEffect != BossEffect::None) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled by Chicot!";
    }
    if (bossDisabledByLuchador_ && blindInfo_.bossEffect != BossEffect::None) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled by Luchador!";
    }
    if (verdantLeafCleared_ && blindInfo_.bossEffect == BossEffect::VerdantLeaf) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled!";
    }
}

int GameState::minAllowedMoney() const {
    return -20 * countOwnedJokers(JokerId::J_CreditCard);
}

bool GameState::buyShopVoucher() {
    if (phase_ != GamePhase::Shop) return false;
    if (!hasShopVoucher_ || shopVoucherSold_) return false;
    const int price = shopVoucherPrice();
    if (money_ - price < minAllowedMoney()) {
        lastMessage_ = "Not enough money!";
        return false;
    }

    money_ -= price;
    shopVoucherSold_ = true;
    if (challenge_ == ChallengeId::Inflation) {
        ++inflationExtraCost_;
        for (auto& o : shopOffers_) if (!o.sold && o.price > 0) o.price += 1;
        for (auto& p : shopPacks_) if (!p.sold && p.price > 0) p.price += 1;
    }
    ownedVouchersMask_ |= (1u << static_cast<uint32_t>(shopVoucherId_));

    switch (shopVoucherId_) {
        case VoucherId::Grabber:
        case VoucherId::NachoTong:
            maxHands_ += 1;
            break;
        case VoucherId::Wasteful:
        case VoucherId::Recyclomancy:
            maxDiscards_ += 1;
            break;
        case VoucherId::PaintBrush:
        case VoucherId::Palette:
            handSize_ += 1;
            break;
        case VoucherId::Hieroglyph:
            ante_ = std::max(1, ante_ - 1);
            maxHands_ = std::max(1, maxHands_ - 1);
            break;
        case VoucherId::Petroglyph:
            ante_ = std::max(1, ante_ - 1);
            maxDiscards_ = std::max(0, maxDiscards_ - 1);
            break;
        case VoucherId::RerollSurplus:
        case VoucherId::RerollGlut:
            rerollCost_ = std::max(1, rerollCost_ - 2);
            break;
        case VoucherId::ClearanceSale:
        case VoucherId::Liquidation:
            for (auto& o : shopOffers_) {
                if (o.sold || o.price <= 0) continue;
                if (o.type == ShopOffer::Type::Joker) {
                    if (o.rental) {
                        o.price = 1;
                    } else {
                        o.price = applyShopDiscount(getJokerDef(o.jokerId).cost + editionExtraCost(o.edition));
                    }
                } else {
                    const ConsumableDef& cdef = getConsumableDef(o.consumableId);
                    if (cdef.kind == ConsumableKind::Planet && ownsJoker(JokerId::J_Astronomer)) {
                        o.price = 0;
                    } else {
                        o.price = applyShopDiscount(cdef.cost);
                    }
                }
            }
            for (auto& p : shopPacks_) {
                if (!p.sold && p.price > 0) {
                    const BoosterPackDef& pdef = getBoosterPackDef(p.type);
                    p.price = (pdef.family == BoosterPackFamily::Celestial && ownsJoker(JokerId::J_Astronomer))
                                  ? 0
                                  : applyShopDiscount(pdef.cost);
                }
            }
            break;
        default:
            break;
    }

    lastMessage_ = std::string("Redeemed ") + getVoucherDef(shopVoucherId_).name + "!";
    return true;
}

bool GameState::buyBoosterPack(int packIdx) {
    if (phase_ != GamePhase::Shop) return false;
    if (packIdx < 0 || packIdx >= static_cast<int>(shopPacks_.size())) return false;
    BoosterPackOffer& pack = shopPacks_[packIdx];
    if (pack.sold) return false;
    if (money_ - pack.price < minAllowedMoney()) {
        lastMessage_ = "Not enough money!";
        return false;
    }

    money_ -= pack.price;
    pack.sold = true;
    if (challenge_ == ChallengeId::Inflation) {
        ++inflationExtraCost_;
        for (auto& o : shopOffers_) if (!o.sold && o.price > 0) o.price += 1;
        for (auto& p : shopPacks_) if (!p.sold && p.price > 0) p.price += 1;
    }
    openBoosterPack(pack.type);
    return true;
}

void GameState::openBoosterPack(BoosterPackType type, GamePhase returnPhase) {
    activePackType_ = type;
    packReturnPhase_ = returnPhase;
    const BoosterPackDef& def = getBoosterPackDef(type);
    packPicksRemaining_ = def.pickCount;
    packChoices_.clear();

    int count = def.cardCount;
    if (def.family == BoosterPackFamily::Arcana && ownsVoucher(VoucherId::OmenGlobe)) {
        count = std::min(5, count + 1);
    }

    auto hasChoiceConsumable = [&](ConsumableId cid) {
        for (const auto& existing : packChoices_) {
            if (existing.kind == PackChoice::Kind::Consumable && existing.consumableId == cid) return true;
        }
        return false;
    };

    if (def.family == BoosterPackFamily::Arcana) {
        std::vector<ConsumableId> pool;
        for (int i = 0; i < tarotCount(); ++i) {
            pool.push_back(static_cast<ConsumableId>(tarotStartIndex() + i));
        }
        std::shuffle(pool.begin(), pool.end(), rng_);
        std::uniform_int_distribution<int> omenRoll(0, 99);
        for (int i = 0; i < count && i < static_cast<int>(pool.size()); ++i) {
            PackChoice ch{};
            ch.kind = PackChoice::Kind::Consumable;
            if (ownsVoucher(VoucherId::OmenGlobe) && omenRoll(rng_) < 20) {
                ConsumableId sid = rollRandomSpectral(true);
                if (!hasChoiceConsumable(sid)) ch.consumableId = sid;
                else ch.consumableId = pool[i];
            } else {
                ch.consumableId = pool[i];
            }
            packChoices_.push_back(ch);
        }
    } else if (def.family == BoosterPackFamily::Spectral) {
        std::vector<ConsumableId> pool;
        for (int i = 0; i < spectralCount() - 2; ++i) {
            pool.push_back(static_cast<ConsumableId>(spectralStartIndex() + i));
        }
        std::shuffle(pool.begin(), pool.end(), rng_);
        std::uniform_int_distribution<int> rareRoll(0, 99);
        for (int i = 0; i < count && i < static_cast<int>(pool.size()); ++i) {
            PackChoice ch{};
            ch.kind = PackChoice::Kind::Consumable;
            const int r = rareRoll(rng_);
            ConsumableId picked = pool[i];
            if (r < 3 && !hasChoiceConsumable(ConsumableId::TheSoul)) picked = ConsumableId::TheSoul;
            else if (r >= 3 && r < 6 && !hasChoiceConsumable(ConsumableId::BlackHole)) picked = ConsumableId::BlackHole;
            ch.consumableId = picked;
            packChoices_.push_back(ch);
        }
    } else if (def.family == BoosterPackFamily::Celestial) {
        std::vector<ConsumableId> pool;
        for (int i = 0; i < planetCount(); ++i) {
            const ConsumableId pid = static_cast<ConsumableId>(planetStartIndex() + i);
            if (isPlanetUnlocked(pid)) pool.push_back(pid);
        }
        std::shuffle(pool.begin(), pool.end(), rng_);
        if (ownsVoucher(VoucherId::Telescope) || deckType_ == DeckType::Nebula) {
            const HandType top = mostPlayedHandType();
            if (top != HandType::None) {
                const ConsumableId topPid = planetForHandType(top);
                auto it = std::find(pool.begin(), pool.end(), topPid);
                if (it != pool.end()) std::iter_swap(pool.begin(), it);
                else if (!pool.empty()) pool[0] = topPid;
            }
        }
        for (int i = 0; i < count && i < static_cast<int>(pool.size()); ++i) {
            PackChoice ch{};
            ch.kind = PackChoice::Kind::Consumable;
            ch.consumableId = pool[i];
            packChoices_.push_back(ch);
        }
    } else if (def.family == BoosterPackFamily::Buffoon) {
        std::vector<JokerId> used;
        const int edMult = (deckType_ == DeckType::Ghost) ? 2 : 1;
        std::uniform_int_distribution<int> stickerRoll(0, 99);
        const int stakeInt = static_cast<int>(stake_);
        for (int i = 0; i < count; ++i) {
            const JokerId jid = rollWeightedShopJoker(used);
            used.push_back(jid);
            PackChoice ch{};
            ch.kind = PackChoice::Kind::Joker;
            ch.jokerId = jid;
            ch.edition = rollCardEdition(edMult);
            if (challenge_ == ChallengeId::NonPerishable) {
                ch.eternal = true;
            } else if (stakeInt >= static_cast<int>(StakeId::Black) &&
                       isEternalCompatible(jid) && stickerRoll(rng_) < 30) {
                ch.eternal = true;
            } else if (stakeInt >= static_cast<int>(StakeId::Orange) &&
                       isPerishableCompatible(jid) && stickerRoll(rng_) < 30) {
                ch.perishable = true;
            }
            if (stakeInt >= static_cast<int>(StakeId::Gold) && stickerRoll(rng_) < 30) {
                ch.rental = true;
            }
            packChoices_.push_back(ch);
        }
    } else if (def.family == BoosterPackFamily::Standard) {
        std::uniform_int_distribution<int> suitDist(0, 3);
        std::uniform_int_distribution<int> rankDist(0, 12);
        std::uniform_int_distribution<int> pct(0, 99);
        std::uniform_int_distribution<int> enhDist(1, 8);
        std::uniform_int_distribution<int> sealDist(1, 4);
        for (int i = 0; i < count; ++i) {
            Card c{};
            c.id = -(i + 1);
            c.suit = static_cast<Suit>(suitDist(rng_));
            c.rank = static_cast<Rank>(rankDist(rng_));
            if (pct(rng_) < 40) c.enhancement = static_cast<Enhancement>(enhDist(rng_));
            c.edition = rollCardEdition(2);
            if (c.edition == Edition::Negative) c.edition = Edition::Polychrome;
            if (pct(rng_) < 20) c.seal = static_cast<Seal>(sealDist(rng_));
            PackChoice ch{};
            ch.kind = PackChoice::Kind::PlayingCard;
            ch.card = c;
            packChoices_.push_back(ch);
        }
    }

    // Arcana & Spectral Packs deal a temporary hand from the deck so card-targeting effects work inside the pack
    if (def.family == BoosterPackFamily::Arcana || def.family == BoosterPackFamily::Spectral) {
        hand_.clear();
        discardPile_.clear();
        drawPile_ = fullDeck_;
        for (Card& c : drawPile_) {
            c.selected = false;
            c.faceDown = false;
            c.debuffed = false;
        }
        std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
        const int dealCount = std::min(std::max(1, handSize_), static_cast<int>(drawPile_.size()));
        for (int i = 0; i < dealCount; ++i) {
            hand_.push_back(drawPile_.back());
            drawPile_.pop_back();
        }
        sortHand(sortMode_);
    }

    phase_ = GamePhase::BoosterPack;
    // Hallucination: 1 in 2 chance to create a Tarot card when any Booster Pack is opened (Blueprint/Brainstorm compatible)
    const int hallCount = countEffectiveJokers(JokerId::J_Hallucination);
    if (hallCount > 0) {
        const int probMult = 1 << std::min(countOwnedJokers(JokerId::J_Oops), 10);
        std::uniform_int_distribution<int> coin(1, 2);
        int made = 0;
        for (int k = 0; k < hallCount; ++k) {
            if (coin(rng_) <= probMult) {
                if (addConsumable(rollRandomTarot())) ++made;
            }
        }
        if (made > 0) {
            for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
                const int tgt = resolveEffectiveJokerIndex(i);
                if (tgt >= 0 && jokers_[tgt].id == JokerId::J_Hallucination) emitJokerNotice(i, "+Tarot", false, true);
            }
        }
    }
    lastMessage_ = std::string("Opened ") + def.name + "! Choose " + std::to_string(packPicksRemaining_) + ".";
}

void GameState::closeBoosterPack() {
    const BoosterPackFamily fam = getBoosterPackDef(activePackType_).family;
    if (fam == BoosterPackFamily::Arcana || fam == BoosterPackFamily::Spectral) {
        hand_.clear();
        discardPile_.clear();
        drawPile_ = fullDeck_;
    }
    if (!pendingPackQueue_.empty()) {
        const auto next = pendingPackQueue_.front();
        pendingPackQueue_.erase(pendingPackQueue_.begin());
        openBoosterPack(next.first, next.second);
        return;
    }
    phase_ = packReturnPhase_;
    packChoices_.clear();
    packPicksRemaining_ = 0;
}

bool GameState::pickPackChoice(int choiceIdx) {
    lastPickUsedConsumable_ = false;
    if (phase_ != GamePhase::BoosterPack) return false;
    if (choiceIdx < 0 || choiceIdx >= static_cast<int>(packChoices_.size())) return false;
    PackChoice& ch = packChoices_[choiceIdx];
    if (ch.picked || packPicksRemaining_ <= 0) return false;

    if (ch.kind == PackChoice::Kind::Joker) {
        if (!addJoker(ch.jokerId, ch.edition)) {
            lastMessage_ = "Joker slots full!";
            return false;
        }
        JokerInstance& added = jokers_.back();
        added.eternal = ch.eternal;
        added.perishableRounds = ch.perishable ? 5 : -1;
        added.rental = ch.rental;
        lastMessage_ = std::string("Added ") + getJokerDef(ch.jokerId).name + "!";
    } else if (ch.kind == PackChoice::Kind::PlayingCard) {
        Card toAdd = ch.card;
        toAdd.id = 0;
        addCardToDeck(toAdd, false);
        lastMessage_ = std::string("Added ") + toAdd.rankName() + " of " + toAdd.suitName() + " to Deck!";
    } else {
        const ConsumableDef& cdef = getConsumableDef(ch.consumableId);
        if (cdef.kind == ConsumableKind::Planet) {
            const int extraLv = (ownsVoucher(VoucherId::Observatory) && cdef.targetHand == mostPlayedHandType()) ? 1 : 0;
            upgradeHandLevel(cdef.targetHand, 1 + extraLv);
            notifyPlanetUsed(ch.consumableId);
            hasLastUsedConsumable_ = true;
            lastUsedConsumable_ = ch.consumableId;
            lastPickUsedConsumable_ = true;
            lastMessage_ = std::string(cdef.name) + ": " + handTypeName(cdef.targetHand) + " leveled up!";
        } else {
            // Arcana / Spectral Pack: use immediately on the dealt pack hand (or global effect)
            pushConsumable(ch.consumableId, false);
            const int tmpIdx = static_cast<int>(consumables_.size()) - 1;
            if (useConsumable(tmpIdx)) {
                lastPickUsedConsumable_ = true;
            } else {
                eraseConsumableAt(tmpIdx);
                // If card-targeting failed because user hasn't selected cards yet, keep clear prompt
                return false;
            }
        }
    }

    ch.picked = true;
    --packPicksRemaining_;
    if (packPicksRemaining_ <= 0) {
        closeBoosterPack();
    }
    return true;
}

void GameState::skipBoosterPack() {
    if (phase_ != GamePhase::BoosterPack) return;
    notifyBoosterPackSkipped();
    closeBoosterPack();
    lastMessage_ = "Skipped Booster Pack!";
}

bool GameState::buyShopOffer(int offerIdx) {
    if (phase_ != GamePhase::Shop) return false;
    if (offerIdx < 0 || offerIdx >= static_cast<int>(shopOffers_.size())) return false;

    ShopOffer& offer = shopOffers_[offerIdx];
    if (offer.sold) return false;
    if (money_ - offer.price < minAllowedMoney()) {
        lastMessage_ = "Not enough money!";
        return false;
    }

    if (offer.type == ShopOffer::Type::Joker) {
        const int baseMax = maxJokerSlots();
        const int effectiveMax = (baseMax <= 0) ? 0 : (baseMax + (offer.edition == Edition::Negative ? 1 : 0));
        if (static_cast<int>(jokers_.size()) >= effectiveMax) {
            lastMessage_ = "Joker slots full!";
            return false;
        }
        money_ -= offer.price;
        offer.sold = true;
        if (challenge_ == ChallengeId::Inflation) {
            ++inflationExtraCost_;
            for (auto& o : shopOffers_) if (!o.sold && o.price > 0) o.price += 1;
            for (auto& p : shopPacks_) if (!p.sold && p.price > 0) p.price += 1;
        }
        JokerInstance ji{offer.jokerId, offer.edition};
        ji.eternal = offer.eternal;
        ji.perishableRounds = offer.perishable ? 5 : -1;
        ji.rental = offer.rental;
        if (ji.id == JokerId::J_Ancient || ji.id == JokerId::J_Castle) {
            ji.targetSuitOrRank = std::uniform_int_distribution<int>(0, 3)(rng_);
        } else if (ji.id == JokerId::J_Mail) {
            ji.targetSuitOrRank = std::uniform_int_distribution<int>(0, 12)(rng_);
        } else if (ji.id == JokerId::J_TodoList) {
            ji.targetSuitOrRank = std::uniform_int_distribution<int>(
                static_cast<int>(HandType::HighCard), static_cast<int>(HandType::StraightFlush))(rng_);
        } else if (ji.id == JokerId::J_Idol && !fullDeck_.empty()) {
            const Card& dc = fullDeck_[std::uniform_int_distribution<size_t>(0, fullDeck_.size() - 1)(rng_)];
            ji.targetSuitOrRank = static_cast<int>(dc.suit) * 13 + static_cast<int>(dc.rank);
        }
        jokers_.push_back(ji);
        lastMessage_ = std::string("Bought ") + getJokerDef(offer.jokerId).name + "!";
        return true;
    } else {
        const ConsumableDef& def = getConsumableDef(offer.consumableId);
        if (def.kind == ConsumableKind::Planet &&
            static_cast<int>(consumables_.size()) >= maxConsumableSlots()) {
            money_ -= offer.price;
            offer.sold = true;
            if (challenge_ == ChallengeId::Inflation) {
                ++inflationExtraCost_;
                for (auto& o : shopOffers_) if (!o.sold && o.price > 0) o.price += 1;
                for (auto& p : shopPacks_) if (!p.sold && p.price > 0) p.price += 1;
            }
            const int extraLv = (ownsVoucher(VoucherId::Observatory) && def.targetHand == mostPlayedHandType()) ? 1 : 0;
            upgradeHandLevel(def.targetHand, 1 + extraLv);
            notifyPlanetUsed(offer.consumableId);
            hasLastUsedConsumable_ = true;
            lastUsedConsumable_ = offer.consumableId;
            lastMessage_ = std::string(def.name) + ": " + handTypeName(def.targetHand) + " leveled up!";
            return true;
        }
        if (static_cast<int>(consumables_.size()) >= maxConsumableSlots()) {
            lastMessage_ = "Item slots full!";
            return false;
        }
        money_ -= offer.price;
        offer.sold = true;
        if (challenge_ == ChallengeId::Inflation) {
            ++inflationExtraCost_;
            for (auto& o : shopOffers_) if (!o.sold && o.price > 0) o.price += 1;
            for (auto& p : shopPacks_) if (!p.sold && p.price > 0) p.price += 1;
        }
        pushConsumable(offer.consumableId, false);
        lastMessage_ = std::string("Bought ") + def.name + "!";
        return true;
    }
}

bool GameState::canBuyAndUseShopOffer(int offerIdx) const {
    if (phase_ != GamePhase::Shop) return false;
    if (offerIdx < 0 || offerIdx >= static_cast<int>(shopOffers_.size())) return false;
    const ShopOffer& offer = shopOffers_[offerIdx];
    if (offer.sold || offer.type != ShopOffer::Type::Consumable) return false;
    if (money_ - offer.price < minAllowedMoney()) return false;
    return canUseConsumableId(offer.consumableId);
}

bool GameState::buyAndUseShopOffer(int offerIdx) {
    if (phase_ != GamePhase::Shop) return false;
    if (offerIdx < 0 || offerIdx >= static_cast<int>(shopOffers_.size())) return false;
    ShopOffer& offer = shopOffers_[offerIdx];
    if (offer.sold || offer.type != ShopOffer::Type::Consumable) return false;
    if (money_ - offer.price < minAllowedMoney()) {
        lastMessage_ = "Not enough money!";
        return false;
    }
    if (!canUseConsumableId(offer.consumableId)) {
        lastMessage_ = "Cannot use this card right now!";
        return false;
    }

    const int price = offer.price;
    const ConsumableId cid = offer.consumableId;
    money_ -= price;
    pushConsumable(cid, false);
    const int tmpIdx = static_cast<int>(consumables_.size()) - 1;
    if (!useConsumable(tmpIdx)) {
        eraseConsumableAt(tmpIdx);
        money_ += price;
        return false;
    }

    offer.sold = true;
    if (challenge_ == ChallengeId::Inflation) {
        ++inflationExtraCost_;
        for (auto& o : shopOffers_) if (!o.sold && o.price > 0) o.price += 1;
        for (auto& p : shopPacks_) if (!p.sold && p.price > 0) p.price += 1;
    }
    return true;
}

bool GameState::rerollShop() {
    if (phase_ != GamePhase::Shop) return false;
    if (freeRerollsLeft_ > 0) {
        --freeRerollsLeft_;
    } else {
        if (money_ - rerollCost_ < minAllowedMoney()) {
            lastMessage_ = "Need $" + std::to_string(rerollCost_) + " to reroll!";
            return false;
        }
        money_ -= rerollCost_;
        ++rerollCost_;
    }
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (jokers_[i].isPerished()) continue;
        if (jokers_[i].id == JokerId::J_Flash) {
            jokers_[i].bonusMult += 2;
            emitJokerNotice(i, "+2M", true, false);
        }
    }
    populateShopOffers();
    lastMessage_ = "Shop rerolled!";
    return true;
}

bool GameState::sellJoker(int jokerIdx) {
    if (jokerIdx < 0 || jokerIdx >= static_cast<int>(jokers_.size())) return false;
    if (jokers_[jokerIdx].eternal) {
        lastMessage_ = "Eternal Joker cannot be sold!";
        return false;
    }
    const JokerInstance sold = jokers_[jokerIdx];
    const int val = sold.sellValue();
    const char* name = sold.def().name;
    jokers_.erase(jokers_.begin() + jokerIdx);
    money_ += val;
    notifyCardSold(-1);

    if (disabledJokerIndex_ == jokerIdx) {
        disabledJokerIndex_ = -1;
    } else if (disabledJokerIndex_ > jokerIdx) {
        --disabledJokerIndex_;
    }

    // Diet Cola: selling creates a free Double Tag (only if not perished)
    if (!sold.isPerished() && sold.id == JokerId::J_DietCola) {
        if (pendingTags_.size() < 12) {
            pendingTags_.push_back(SkipTagId::Double);
        }
        lastMessage_ = "Diet Cola: created a free Double Tag!";
        return true;
    }

    // Luchador: selling disables the current Boss Blind (only if not perished)
    if (!sold.isPerished() && sold.id == JokerId::J_Luchador && phase_ == GamePhase::Playing &&
        blindInfo_.bossEffect != BossEffect::None) {
        bossDisabledByLuchador_ = true;
        disableCurrentBossBlind("Disabled by Luchador!");
        lastMessage_ = "Luchador disabled the Boss Blind!";
        return true;
    }

    // Verdant Leaf: selling any Joker clears the card debuff
    if (phase_ == GamePhase::Playing && blindInfo_.bossEffect == BossEffect::VerdantLeaf && !verdantLeafCleared_) {
        disableCurrentBossBlind("Verdant Leaf disabled!");
        lastMessage_ = "Sold " + std::string(name) + ": Verdant Leaf disabled!";
        return true;
    }

    if (!sold.isPerished() && sold.id == JokerId::J_Invisible && sold.counter >= 2 &&
        !jokers_.empty() && static_cast<int>(jokers_.size()) < maxJokerSlots()) {
        std::uniform_int_distribution<size_t> dist(0, jokers_.size() - 1);
        JokerInstance copy = jokers_[dist(rng_)];
        if (copy.edition == Edition::Negative) copy.edition = Edition::Base; // Balatro: Invisible removes Negative
        jokers_.push_back(copy);
        lastMessage_ = std::string("Invisible Joker duplicated ") + copy.def().name + "!";
        return true;
    }

    lastMessage_ = std::string("Sold ") + name + " (+$" + std::to_string(val) + ")";
    return true;
}

bool GameState::moveJokerLeft(int jokerIdx) {
    if (jokerIdx <= 0 || jokerIdx >= static_cast<int>(jokers_.size())) return false;
    std::swap(jokers_[jokerIdx], jokers_[jokerIdx - 1]);
    if (disabledJokerIndex_ == jokerIdx) disabledJokerIndex_ = jokerIdx - 1;
    else if (disabledJokerIndex_ == jokerIdx - 1) disabledJokerIndex_ = jokerIdx;
    return true;
}

bool GameState::moveJokerRight(int jokerIdx) {
    if (jokerIdx < 0 || jokerIdx + 1 >= static_cast<int>(jokers_.size())) return false;
    std::swap(jokers_[jokerIdx], jokers_[jokerIdx + 1]);
    if (disabledJokerIndex_ == jokerIdx) disabledJokerIndex_ = jokerIdx + 1;
    else if (disabledJokerIndex_ == jokerIdx + 1) disabledJokerIndex_ = jokerIdx;
    return true;
}

bool GameState::sellConsumable(int consIdx) {
    if (consIdx < 0 || consIdx >= static_cast<int>(consumables_.size())) return false;
    const char* name = getConsumableDef(consumables_[consIdx]).name;
    eraseConsumableAt(consIdx);
    money_ += 1;
    notifyCardSold(-1);
    lastMessage_ = std::string("Sold ") + name + " (+$1)";
    return true;
}

bool GameState::moveConsumableLeft(int consIdx) {
    if (consIdx <= 0 || consIdx >= static_cast<int>(consumables_.size())) return false;
    syncConsumableNegativeSize();
    std::swap(consumables_[consIdx], consumables_[consIdx - 1]);
    std::swap(consumableNegative_[consIdx], consumableNegative_[consIdx - 1]);
    return true;
}

bool GameState::moveConsumableRight(int consIdx) {
    if (consIdx < 0 || consIdx + 1 >= static_cast<int>(consumables_.size())) return false;
    syncConsumableNegativeSize();
    std::swap(consumables_[consIdx], consumables_[consIdx + 1]);
    std::swap(consumableNegative_[consIdx], consumableNegative_[consIdx + 1]);
    return true;
}

bool GameState::canUseConsumableId(ConsumableId id) const {
    const ConsumableDef& def = getConsumableDef(id);

    if (def.kind == ConsumableKind::Planet) return true;

    if (def.kind == ConsumableKind::Spectral) {
        if (id == ConsumableId::BlackHole) return true;
        if (id == ConsumableId::TheSoul || id == ConsumableId::Wraith) {
            return static_cast<int>(jokers_.size()) < maxJokerSlots();
        }
        if (id == ConsumableId::Ectoplasm || id == ConsumableId::Hex) {
            for (const auto& j : jokers_) {
                if (j.edition == Edition::Base) return true;
            }
            return false;
        }
        if (id == ConsumableId::Ankh) return !jokers_.empty();
        if ((phase_ != GamePhase::Playing && !packHasHand()) || hand_.empty()) return false;
        if (id == ConsumableId::Familiar || id == ConsumableId::Grim ||
            id == ConsumableId::Incantation || id == ConsumableId::Sigil ||
            id == ConsumableId::Ouija || id == ConsumableId::Immolate) {
            return true;
        }
        return selectedCount() == 1;
    }

    // Tarot cards
    if (id == ConsumableId::TheHermit || id == ConsumableId::Temperance ||
        id == ConsumableId::TheHighPriestess || id == ConsumableId::TheEmperor) {
        return true;
    }
    if (id == ConsumableId::TheFool) return hasLastUsedConsumable_;
    if (id == ConsumableId::WheelOfFortune) {
        for (const auto& j : jokers_) {
            if (j.edition == Edition::Base) return true;
        }
        return false;
    }
    if (id == ConsumableId::Judgement) {
        return static_cast<int>(jokers_.size()) < maxJokerSlots();
    }
    if (phase_ != GamePhase::Playing && !packHasHand()) return false;
    const int sel = selectedCount();
    if (id == ConsumableId::Death) return sel == 2;
    return sel >= 1 && sel <= def.maxSelect;
}

bool GameState::canUseConsumable(int consIdx) const {
    if (consIdx < 0 || consIdx >= static_cast<int>(consumables_.size())) return false;
    return canUseConsumableId(consumables_[consIdx]);
}

bool GameState::useConsumable(int consIdx) {
    if (consIdx < 0 || consIdx >= static_cast<int>(consumables_.size())) return false;

    const ConsumableId id = consumables_[consIdx];
    const ConsumableDef& def = getConsumableDef(id);

    auto recordUsed = [&](ConsumableId usedId) {
        if (usedId != ConsumableId::TheFool) {
            hasLastUsedConsumable_ = true;
            lastUsedConsumable_ = usedId;
        }
    };

    if (def.kind == ConsumableKind::Planet) {
        const int extraLv = (ownsVoucher(VoucherId::Observatory) && def.targetHand == mostPlayedHandType()) ? 1 : 0;
        upgradeHandLevel(def.targetHand, 1 + extraLv);
        notifyPlanetUsed(id);
        recordUsed(id);
        const HandLevel& hl = handLevels_[static_cast<size_t>(def.targetHand)];
        eraseConsumableAt(consIdx);
        lastMessage_ = std::string(def.name) + ": " + handTypeName(def.targetHand) +
                       " -> Lvl " + std::to_string(hl.level) + "!";
        return true;
    }

    if (def.kind == ConsumableKind::Spectral) {
        if (id == ConsumableId::BlackHole) {
            for (size_t t = 1; t < static_cast<size_t>(HandType::Count); ++t) {
                if (t == static_cast<size_t>(HandType::RoyalFlush)) continue;
                handLevels_[t].level += 1;
            }
            eraseConsumableAt(consIdx);
            lastMessage_ = "Black Hole: ALL poker hands +1 Level!";
            return true;
        }
        if (id == ConsumableId::TheSoul) {
            static constexpr JokerId kLegendaries[5] = {
                JokerId::J_Caino, JokerId::J_Triboulet, JokerId::J_Yorick,
                JokerId::J_Chicot, JokerId::J_Perkeo
            };
            std::vector<JokerId> pool;
            for (JokerId lj : kLegendaries) {
                if (ownsJoker(JokerId::J_RingMaster) || !ownsJokerAny(lj)) pool.push_back(lj);
            }
            if (pool.empty()) pool.push_back(JokerId::J_Triboulet);
            std::uniform_int_distribution<size_t> d(0, pool.size() - 1);
            const JokerId chosen = pool[d(rng_)];
            if (!addJoker(chosen)) {
                lastMessage_ = "The Soul: Joker slots full!";
                return false;
            }
            eraseConsumableAt(consIdx);
            lastMessage_ = std::string("The Soul: created ") + getJokerDef(chosen).name + "!";
            return true;
        }
        if (id == ConsumableId::Wraith) {
            std::vector<JokerId> rares;
            for (int i = 0; i < totalJokerCount(); ++i) {
                const JokerId jid = static_cast<JokerId>(i);
                if (getJokerDef(jid).rarity == 3 && (ownsJoker(JokerId::J_RingMaster) || !ownsJokerAny(jid))) {
                    rares.push_back(jid);
                }
            }
            if (rares.empty()) return false;
            std::uniform_int_distribution<size_t> d(0, rares.size() - 1);
            const JokerId chosen = rares[d(rng_)];
            if (!addJoker(chosen)) {
                lastMessage_ = "Wraith: Joker slots full!";
                return false;
            }
            money_ = 0;
            eraseConsumableAt(consIdx);
            lastMessage_ = std::string("Wraith: created ") + getJokerDef(chosen).name + " (money -> $0)!";
            return true;
        }
        if (id == ConsumableId::Ectoplasm) {
            std::vector<size_t> eligible;
            for (size_t i = 0; i < jokers_.size(); ++i) {
                if (jokers_[i].edition == Edition::Base) eligible.push_back(i);
            }
            if (eligible.empty()) {
                lastMessage_ = "Ectoplasm: no base-edition Joker!";
                return false;
            }
            std::uniform_int_distribution<size_t> d(0, eligible.size() - 1);
            const size_t idx = eligible[d(rng_)];
            jokers_[idx].edition = Edition::Negative;
            handSize_ = std::max(1, handSize_ - 1);
            eraseConsumableAt(consIdx);
            lastMessage_ = std::string("Ectoplasm: ") + jokers_[idx].def().name + " -> Negative (-1 hand size)!";
            return true;
        }
        if (id == ConsumableId::Hex) {
            std::vector<size_t> eligible;
            for (size_t i = 0; i < jokers_.size(); ++i) {
                if (jokers_[i].edition == Edition::Base) eligible.push_back(i);
            }
            if (eligible.empty()) {
                lastMessage_ = "Hex: no base-edition Joker!";
                return false;
            }
            std::uniform_int_distribution<size_t> d(0, eligible.size() - 1);
            const size_t pickedIdx = eligible[d(rng_)];
            const char* pickedName = jokers_[pickedIdx].def().name;
            jokers_[pickedIdx].edition = Edition::Polychrome;
            // Preserve the picked Joker and all Eternal Jokers; destroy all others
            std::vector<JokerInstance> kept;
            int newDisabled = -1;
            for (size_t i = 0; i < jokers_.size(); ++i) {
                if (i == pickedIdx || jokers_[i].eternal) {
                    if (static_cast<int>(i) == disabledJokerIndex_) {
                        newDisabled = static_cast<int>(kept.size());
                    }
                    kept.push_back(jokers_[i]);
                }
            }
            jokers_ = std::move(kept);
            disabledJokerIndex_ = newDisabled;
            eraseConsumableAt(consIdx);
            lastMessage_ = std::string("Hex: ") + pickedName + " -> Polychrome!";
            return true;
        }
        if (id == ConsumableId::Ankh) {
            if (jokers_.empty()) {
                lastMessage_ = "Ankh: no Joker to copy!";
                return false;
            }
            std::uniform_int_distribution<size_t> d(0, jokers_.size() - 1);
            const size_t pickedIdx = d(rng_);
            JokerInstance chosen = jokers_[pickedIdx];
            JokerInstance copy = chosen;
            if (copy.edition == Edition::Negative) copy.edition = Edition::Base;
            // Preserve the chosen Joker and all Eternal Jokers; destroy all others
            std::vector<JokerInstance> kept;
            int newDisabled = -1;
            for (size_t i = 0; i < jokers_.size(); ++i) {
                if (i == pickedIdx || jokers_[i].eternal) {
                    if (static_cast<int>(i) == disabledJokerIndex_) {
                        newDisabled = static_cast<int>(kept.size());
                    }
                    kept.push_back(jokers_[i]);
                }
            }
            jokers_ = std::move(kept);
            disabledJokerIndex_ = newDisabled;
            if (static_cast<int>(jokers_.size()) < maxJokerSlots()) {
                jokers_.push_back(copy);
            }
            eraseConsumableAt(consIdx);
            lastMessage_ = std::string("Ankh: duplicated ") + chosen.def().name + "!";
            return true;
        }

        if ((phase_ != GamePhase::Playing && !packHasHand()) || hand_.empty()) {
            lastMessage_ = "Must be in a round with cards in hand!";
            return false;
        }

        auto syncHandCardToDeck = [&](const Card& hc) {
            for (Card& dc : fullDeck_) {
                if (dc.id == hc.id) {
                    dc.suit = hc.suit;
                    dc.rank = hc.rank;
                    dc.enhancement = hc.enhancement;
                    dc.edition = hc.edition;
                    dc.seal = hc.seal;
                    break;
                }
            }
        };

        if (id == ConsumableId::Familiar || id == ConsumableId::Grim || id == ConsumableId::Incantation) {
            std::uniform_int_distribution<size_t> hDist(0, hand_.size() - 1);
            const int victimId = hand_[hDist(rng_)].id;
            destroyCardFromDeck(victimId);

            std::uniform_int_distribution<int> suitDist(0, 3);
            std::uniform_int_distribution<int> enhDist(1, 8);
            const int addCount = (id == ConsumableId::Familiar) ? 3 : ((id == ConsumableId::Grim) ? 2 : 4);
            for (int k = 0; k < addCount; ++k) {
                Card nc{};
                nc.suit = static_cast<Suit>(suitDist(rng_));
                if (id == ConsumableId::Familiar) {
                    nc.rank = static_cast<Rank>(static_cast<int>(Rank::Jack) + std::uniform_int_distribution<int>(0, 2)(rng_));
                } else if (id == ConsumableId::Grim) {
                    nc.rank = Rank::Ace;
                } else {
                    nc.rank = static_cast<Rank>(std::uniform_int_distribution<int>(0, 8)(rng_));
                }
                nc.enhancement = static_cast<Enhancement>(enhDist(rng_));
                addCardToDeck(nc, false);
                Card inHand = fullDeck_.back();
                inHand.selected = false;
                refreshCardDebuff(inHand);
                hand_.push_back(inHand);
            }
            sortHand(sortMode_);
            eraseConsumableAt(consIdx);
            lastMessage_ = std::string(def.name) + ": destroyed 1, added " + std::to_string(addCount) + " enhanced cards!";
            return true;
        }
        if (id == ConsumableId::Sigil) {
            const Suit s = static_cast<Suit>(std::uniform_int_distribution<int>(0, 3)(rng_));
            for (Card& c : hand_) {
                c.suit = s;
                refreshCardDebuff(c);
                syncHandCardToDeck(c);
            }
            sortHand(sortMode_);
            eraseConsumableAt(consIdx);
            lastMessage_ = "Sigil: converted hand to 1 suit!";
            return true;
        }
        if (id == ConsumableId::Ouija) {
            const Rank r = static_cast<Rank>(std::uniform_int_distribution<int>(0, 12)(rng_));
            for (Card& c : hand_) {
                c.rank = r;
                refreshCardDebuff(c);
                syncHandCardToDeck(c);
            }
            handSize_ = std::max(1, handSize_ - 1);
            sortHand(sortMode_);
            eraseConsumableAt(consIdx);
            lastMessage_ = "Ouija: converted hand to 1 rank (-1 hand size)!";
            return true;
        }
        if (id == ConsumableId::Immolate) {
            std::vector<int> ids;
            for (const Card& c : hand_) ids.push_back(c.id);
            std::shuffle(ids.begin(), ids.end(), rng_);
            const int killN = std::min(5, static_cast<int>(ids.size()));
            for (int k = 0; k < killN; ++k) destroyCardFromDeck(ids[k]);
            money_ += 20;
            eraseConsumableAt(consIdx);
            lastMessage_ = "Immolate: destroyed " + std::to_string(killN) + " cards, gained +$20!";
            return true;
        }

        if (selectedCount() != 1) {
            lastMessage_ = std::string(def.name) + ": select 1 card first!";
            return false;
        }
        for (Card& c : hand_) {
            if (!c.selected) continue;
            c.selected = false;
            if (id == ConsumableId::Talisman) {
                c.seal = Seal::Gold;
                syncHandCardToDeck(c);
                lastMessage_ = "Talisman: added Gold Seal!";
            } else if (id == ConsumableId::DejaVu) {
                c.seal = Seal::Red;
                syncHandCardToDeck(c);
                lastMessage_ = "Deja Vu: added Red Seal!";
            } else if (id == ConsumableId::Trance) {
                c.seal = Seal::Blue;
                syncHandCardToDeck(c);
                lastMessage_ = "Trance: added Blue Seal!";
            } else if (id == ConsumableId::Medium) {
                c.seal = Seal::Purple;
                syncHandCardToDeck(c);
                lastMessage_ = "Medium: added Purple Seal!";
            } else if (id == ConsumableId::Aura) {
                const int er = std::uniform_int_distribution<int>(0, 2)(rng_);
                c.edition = (er == 0) ? Edition::Foil : ((er == 1) ? Edition::Holographic : Edition::Polychrome);
                syncHandCardToDeck(c);
                lastMessage_ = "Aura: added Edition to card!";
            } else if (id == ConsumableId::Cryptid) {
                const Card src = c;
                for (int k = 0; k < 2; ++k) {
                    Card dup = src;
                    dup.id = 0;
                    dup.selected = false;
                    addCardToDeck(dup, false);
                    Card inHand = fullDeck_.back();
                    refreshCardDebuff(inHand);
                    hand_.push_back(inHand);
                }
                sortHand(sortMode_);
                lastMessage_ = "Cryptid: created 2 copies of card!";
            }
            break;
        }
        eraseConsumableAt(consIdx);
        return true;
    }

    if (id == ConsumableId::TheHermit) {
        const int gain = std::min(20, std::max(0, money_));
        money_ += gain;
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);
        lastMessage_ = "The Hermit: +$" + std::to_string(gain) + "!";
        return true;
    }

    if (id == ConsumableId::Temperance) {
        int sum = 0;
        for (const auto& j : jokers_) sum += j.sellValue();
        const int gain = std::min(50, sum);
        money_ += gain;
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);
        lastMessage_ = "Temperance: +$" + std::to_string(gain) + "!";
        return true;
    }

    if (id == ConsumableId::TheFool) {
        if (!hasLastUsedConsumable_) {
            lastMessage_ = "No Tarot or Planet used yet!";
            return false;
        }
        ++tarotsUsedThisRun_;
        eraseConsumableAt(consIdx);
        if (static_cast<int>(consumables_.size()) < maxConsumableSlots()) {
            pushConsumable(lastUsedConsumable_, false);
        }
        lastMessage_ = std::string("The Fool created ") + getConsumableDef(lastUsedConsumable_).name + "!";
        return true;
    }

    if (id == ConsumableId::TheHighPriestess) {
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);
        int created = 0;
        for (int k = 0; k < 2 && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++k) {
            pushConsumable(rollRandomPlanet(), false);
            ++created;
        }
        lastMessage_ = "High Priestess: created " + std::to_string(created) + " Planet(s)!";
        return true;
    }

    if (id == ConsumableId::TheEmperor) {
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);
        int created = 0;
        for (int k = 0; k < 2 && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++k) {
            pushConsumable(rollRandomTarot(), false);
            ++created;
        }
        lastMessage_ = "The Emperor: created " + std::to_string(created) + " Tarot(s)!";
        return true;
    }

    if (id == ConsumableId::WheelOfFortune) {
        std::vector<size_t> eligible;
        for (size_t i = 0; i < jokers_.size(); ++i) {
            if (jokers_[i].edition == Edition::Base) eligible.push_back(i);
        }
        if (eligible.empty()) {
            lastMessage_ = "No base-edition Joker!";
            return false;
        }
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);

        const int probMult = 1 << std::min(countOwnedJokers(JokerId::J_Oops), 10);
        std::uniform_int_distribution<int> roll(1, 4);
        if (roll(rng_) <= probMult) {
            std::uniform_int_distribution<size_t> pick(0, eligible.size() - 1);
            const size_t targetIdx = eligible[pick(rng_)];
            std::uniform_int_distribution<int> edRoll(1, 100);
            const int er = edRoll(rng_);
            Edition newEd = Edition::Foil;
            const char* edName = "Foil";
            if (er <= 15)      { newEd = Edition::Polychrome;  edName = "Polychrome"; }
            else if (er <= 50) { newEd = Edition::Holographic; edName = "Holographic"; }
            jokers_[targetIdx].edition = newEd;
            lastMessage_ = std::string(jokers_[targetIdx].def().name) + " became " + edName + "!";
        } else {
            lastMessage_ = "Nope!";
        }
        return true;
    }

    if (id == ConsumableId::Judgement) {
        if (static_cast<int>(jokers_.size()) >= maxJokerSlots()) {
            lastMessage_ = "Joker slots full!";
            return false;
        }
        const bool hasShowman = ownsJoker(JokerId::J_RingMaster);
        std::vector<JokerId> pool;
        for (int i = 0; i < totalJokerCount(); ++i) {
            JokerId jid = static_cast<JokerId>(i);
            if (getJokerDef(jid).rarity >= 4) continue; // Judgement cannot create Legendary Jokers
            if (jid == JokerId::J_Cavendish && !grosMichelExtinct_) continue;
            if (hasShowman || !ownsJokerAny(jid)) pool.push_back(jid);
        }
        if (pool.empty()) return false;
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);

        std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
        JokerId chosen = pool[dist(rng_)];
        addJoker(chosen);
        lastMessage_ = std::string("Judgement created ") + getJokerDef(chosen).name + "!";
        return true;
    }

    if (phase_ != GamePhase::Playing && !packHasHand()) {
        lastMessage_ = "Use during a Blind on selected cards!";
        return false;
    }

    const int sel = selectedCount();
    if (id == ConsumableId::Death) {
        if (sel != 2) {
            lastMessage_ = "Select exactly 2 cards for Death!";
            return false;
        }
        int leftIdx = -1, rightIdx = -1;
        for (int i = 0; i < static_cast<int>(hand_.size()); ++i) {
            if (hand_[i].selected) {
                if (leftIdx < 0) leftIdx = i;
                else { rightIdx = i; break; }
            }
        }
        Card& left = hand_[leftIdx];
        const Card& right = hand_[rightIdx];
        const int preservedId = left.id;
        left = right;
        left.id = preservedId;
        left.selected = false;
        refreshCardDebuff(left);
        hand_[rightIdx].selected = false;
        for (Card& dc : fullDeck_) {
            if (dc.id == preservedId) {
                dc = left;
                break;
            }
        }
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);
        lastMessage_ = "Death: converted left card into right card!";
        return true;
    }

    if (sel < 1 || sel > def.maxSelect) {
        lastMessage_ = "Select 1-" + std::to_string(def.maxSelect) + " card(s) first!";
        return false;
    }

    if (id == ConsumableId::TheHangedMan) {
        std::vector<int> idsToDestroy;
        for (const Card& c : hand_) {
            if (c.selected) idsToDestroy.push_back(c.id);
        }
        for (int cid : idsToDestroy) {
            destroyCardFromDeck(cid);
        }
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);
        lastMessage_ = "The Hanged Man: destroyed " + std::to_string(idsToDestroy.size()) + " card(s)!";
        return true;
    }

    if (id == ConsumableId::Strength) {
        int count = 0;
        for (Card& c : hand_) {
            if (c.selected) {
                const int nextRank = (static_cast<int>(c.rank) + 1) % 13;
                c.rank = static_cast<Rank>(nextRank);
                refreshCardDebuff(c);
                c.selected = false;
                for (Card& dc : fullDeck_) {
                    if (dc.id == c.id) {
                        dc.rank = c.rank;
                        break;
                    }
                }
                ++count;
            }
        }
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);
        lastMessage_ = "Strength: increased rank of " + std::to_string(count) + " card(s)!";
        return true;
    }

    if (id == ConsumableId::TheStar || id == ConsumableId::TheMoon ||
        id == ConsumableId::TheSun  || id == ConsumableId::TheWorld) {
        Suit newSuit = Suit::Spades;
        if (id == ConsumableId::TheStar) newSuit = Suit::Diamonds;
        else if (id == ConsumableId::TheMoon) newSuit = Suit::Clubs;
        else if (id == ConsumableId::TheSun) newSuit = Suit::Hearts;

        int count = 0;
        for (Card& c : hand_) {
            if (c.selected) {
                c.suit = newSuit;
                refreshCardDebuff(c);
                c.selected = false;
                for (Card& dc : fullDeck_) {
                    if (dc.id == c.id) {
                        dc.suit = newSuit;
                        break;
                    }
                }
                ++count;
            }
        }
        ++tarotsUsedThisRun_;
        recordUsed(id);
        eraseConsumableAt(consIdx);
        lastMessage_ = std::string(def.name) + ": converted " + std::to_string(count) + " card(s)!";
        return true;
    }

    int enhancedCount = 0;
    for (Card& c : hand_) {
        if (c.selected) {
            c.enhancement = def.targetEnhancement;
            refreshCardDebuff(c);
            c.selected = false;
            for (Card& dc : fullDeck_) {
                if (dc.id == c.id) {
                    dc.enhancement = def.targetEnhancement;
                    break;
                }
            }
            ++enhancedCount;
        }
    }

    ++tarotsUsedThisRun_;
    recordUsed(id);
    eraseConsumableAt(consIdx);
    lastMessage_ = std::string(def.name) + ": enhanced " + std::to_string(enhancedCount) + " card(s)!";
    return true;
}

} // namespace balatro
