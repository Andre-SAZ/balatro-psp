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
    {DeckType::Ghost,     "Ghost Deck",     "2x Joker edition odds, start with Wheel of Fortune",      6, 2},
    {DeckType::Abandoned, "Abandoned Deck", "Start run with no Face Cards in your deck",               3, 3},
    {DeckType::Checkered, "Checkered Deck", "Start run with 26 Spades and 26 Hearts in deck",          1, 3},
    {DeckType::Zodiac,    "Zodiac Deck",    "+1 Shop offer slot with extra Tarots & Planets",          3, 4},
    {DeckType::Painted,   "Painted Deck",   "+2 hand size, -1 Joker slot",                             4, 3},
    {DeckType::Anaglyph,  "Anaglyph Deck",  "Gain +$5 Double Tag bonus after each Boss Blind",         2, 4},
    {DeckType::Plasma,    "Plasma Deck",    "Balance Chips and Mult; 2x base Blind size",              4, 2},
    {DeckType::Erratic,   "Erratic Deck",   "All Ranks and Suits in deck are randomized",              2, 3},
}};
} // namespace

const DeckDef& getDeckDef(DeckType type) {
    const size_t idx = static_cast<size_t>(type);
    return kDeckDefs[idx < kDeckDefs.size() ? idx : 0];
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

void GameState::startNewRun(uint32_t seed, DeckType deck, bool goToBlindSelect) {
    rng_.seed(seed);
    deckType_ = deck;
    handLevels_ = createDefaultHandLevels();
    jokers_.clear();
    consumables_.clear();
    shopOffers_.clear();
    lastMessage_.clear();

    maxHands_ = 4;
    if (deck == DeckType::Blue) maxHands_ = 5;
    else if (deck == DeckType::Black) maxHands_ = 3;

    maxDiscards_ = (deck == DeckType::Red) ? 4 : 3;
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
    playedCardIdsThisAnte_.clear();
    ante_ = 1;
    rollBossForCurrentAnte();
    buildStandardDeck();

    if (deck == DeckType::Magic) {
        consumables_.push_back(ConsumableId::TheFool);
        consumables_.push_back(ConsumableId::TheFool);
    } else if (deck == DeckType::Ghost) {
        consumables_.push_back(ConsumableId::WheelOfFortune);
    }

    if (goToBlindSelect) {
        ante_ = 1;
        blindType_ = BlindType::Small;
        blindInfo_ = createBlindInfo(ante_, blindType_);
        if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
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
    for (Card& c : hand_) c.debuffed = false;
    for (Card& c : drawPile_) c.debuffed = false;
    for (Card& c : discardPile_) c.debuffed = false;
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
        blindInfo_ = createBlindInfo(ante_, blindType_, forcedBoss);
    } else {
        blindInfo_ = createBlindInfo(ante_, blindType_);
    }
    if (deckType_ == DeckType::Plasma) {
        blindInfo_.targetScore *= 2;
    }
    discardsUsedThisRound_ = 0;
    handsPlayedThisRoundCount_ = 0;
    handsPlayedThisRoundMask_ = 0;
    mouthLockedHand_ = HandType::None;
    disabledJokerIndex_ = -1;
    forcedSelectedCardId_ = -1;
    verdantLeafCleared_ = false;

    // Chicot disables Boss Blind special effect
    if (ownsJoker(JokerId::J_Chicot) && blindInfo_.bossEffect != BossEffect::None) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled by Chicot!";
    }

    // Randomize per-round target suits/ranks/hands for stateful Jokers
    {
        std::uniform_int_distribution<int> suitDist(0, 3);
        std::uniform_int_distribution<int> rankDist(0, 12);
        std::uniform_int_distribution<int> handDist(static_cast<int>(HandType::HighCard),
                                                    static_cast<int>(HandType::StraightFlush));
        for (auto& j : jokers_) {
            if (j.id == JokerId::J_Castle || j.id == JokerId::J_Ancient) {
                j.targetSuitOrRank = suitDist(rng_);
            } else if (j.id == JokerId::J_Mail) {
                j.targetSuitOrRank = rankDist(rng_);
            } else if (j.id == JokerId::J_TodoList) {
                j.targetSuitOrRank = handDist(rng_);
            }
        }
    }

    // Ceremonial Dagger: destroy Joker to the right and add 2x its sell value to Mult
    for (size_t i = 0; i < jokers_.size(); ++i) {
        if (jokers_[i].id == JokerId::J_Ceremonial && i + 1 < jokers_.size()) {
            jokers_[i].bonusMult += jokers_[i + 1].sellValue() * 2;
            jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(i + 1));
        }
    }

    // Madness: on Small or Big Blind, gain X0.5 Mult and destroy a random other Joker
    if (blindType_ == BlindType::Small || blindType_ == BlindType::Big) {
        for (size_t i = 0; i < jokers_.size(); ++i) {
            if (jokers_[i].id == JokerId::J_Madness) {
                jokers_[i].xMultHundredths += 50;
                if (jokers_.size() > 1) {
                    std::vector<size_t> victims;
                    victims.reserve(jokers_.size() - 1);
                    for (size_t k = 0; k < jokers_.size(); ++k) {
                        if (k != i) victims.push_back(k);
                    }
                    std::uniform_int_distribution<size_t> dist(0, victims.size() - 1);
                    const size_t victim = victims[dist(rng_)];
                    jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(victim));
                    if (victim < i) --i;
                }
            }
        }
    }

    // Marble Joker: add one Stone card to deck when Blind is selected
    const int marbleCount = countOwnedJokers(JokerId::J_Marble);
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
    }

    // Cartomancer: create a Tarot card when Blind is selected (must have room)
    const int cartomancerCount = countOwnedJokers(JokerId::J_Cartomancer);
    for (int c = 0; c < cartomancerCount && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++c) {
        consumables_.push_back(rollRandomTarot());
    }

    // Riff-Raff: create up to 2 Common Jokers when Blind is selected (must have room)
    const int riffRaffCount = countOwnedJokers(JokerId::J_RiffRaff);
    if (riffRaffCount > 0) {
        std::vector<JokerId> commons;
        for (int i = 0; i < totalJokerCount(); ++i) {
            JokerId jid = static_cast<JokerId>(i);
            if (getJokerDef(jid).rarity != 1) continue;
            if (jid == JokerId::J_Cavendish && !grosMichelExtinct_) continue;
            if (ownsJoker(JokerId::J_RingMaster) || !ownsJoker(jid)) commons.push_back(jid);
        }
        std::shuffle(commons.begin(), commons.end(), rng_);
        size_t ci = 0;
        for (int r = 0; r < riffRaffCount * 2 && static_cast<int>(jokers_.size()) < maxJokerSlots() && ci < commons.size(); ++r) {
            jokers_.push_back(JokerInstance{commons[ci++]});
        }
    }

    int bonusHands = 0;
    int bonusDiscards = 0;
    bool zeroDiscards = false;
    for (const auto& j : jokers_) {
        if (j.id == JokerId::J_Troubadour) bonusHands -= 1;
        else if (j.id == JokerId::J_Drunkard) bonusDiscards += 1;
        else if (j.id == JokerId::J_MerryAndy) bonusDiscards += 3;
        else if (j.id == JokerId::J_Burglar) { bonusHands += 3; zeroDiscards = true; }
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
    phase_ = GamePhase::Playing;
    lastPlayed_.clear();
    lastBreakdown_ = ScoreBreakdown{};
    lastMessage_.clear();

    const bool pareidolia = ownsJoker(JokerId::J_Pareidolia);
    const bool smeared = ownsJoker(JokerId::J_Smeared);
    drawPile_ = fullDeck_;
    for (Card& c : drawPile_) {
        c.selected = false;
        c.debuffed = isCardDebuffedByBlind(c, blindInfo_, pareidolia, smeared) ||
                     (blindInfo_.bossEffect == BossEffect::ThePillar && isCardPlayedThisAnte(c.id));
    }
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);

    hand_.clear();
    discardPile_.clear();
    drawUpToHandSize();

    // Certificate: when round begins, add a random playing card with a random Seal to deck and hand
    const int certCount = countOwnedJokers(JokerId::J_Certificate);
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
    }

    sortHand(sortMode_);
    refreshCeruleanBellSelection();
}

void GameState::triggerPerkeoOnLeaveShop() {
    if (phase_ != GamePhase::Shop || consumables_.empty()) return;
    const int perkeos = countOwnedJokers(JokerId::J_Perkeo);
    if (perkeos <= 0) return;
    std::uniform_int_distribution<size_t> dist(0, consumables_.size() - 1);
    for (int p = 0; p < perkeos; ++p) {
        const ConsumableId chosen = consumables_[dist(rng_)];
        consumables_.push_back(chosen);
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
        playedCardIdsThisAnte_.clear();
        rollBossForCurrentAnte();
    }
    blindInfo_ = (blindType_ == BlindType::Boss)
        ? createBlindInfo(ante_, blindType_, currentAnteBoss_)
        : createBlindInfo(ante_, blindType_);
    if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
    roundScore_ = 0;
    handsLeft_ = maxHands_;
    discardsLeft_ = maxDiscards_;
    phase_ = GamePhase::BlindSelect;
}

void GameState::startSelectedBlind() {
    startBlind(ante_, blindType_);
}

bool GameState::skipCurrentBlind() {
    if (phase_ != GamePhase::BlindSelect) return false;
    if (blindType_ == BlindType::Boss) return false; // Cannot skip Boss Blind

    money_ += 5;
    ++blindsSkippedThisRun_;
    lastMessage_ = "Skipped Blind! +$5 Tag Bonus";
    if (blindType_ == BlindType::Small) {
        blindType_ = BlindType::Big;
    } else if (blindType_ == BlindType::Big) {
        blindType_ = BlindType::Boss;
    }
    blindInfo_ = (blindType_ == BlindType::Boss)
        ? createBlindInfo(ante_, blindType_, currentAnteBoss_)
        : createBlindInfo(ante_, blindType_);
    if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
    return true;
}

bool GameState::ownsJoker(JokerId id) const {
    for (const auto& j : jokers_) {
        if (j.id == id) return true;
    }
    return false;
}

int GameState::countOwnedJokers(JokerId id) const {
    int count = 0;
    for (const auto& j : jokers_) {
        if (j.id == id) ++count;
    }
    return count;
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

void GameState::populateShopOffers() {
    shopOffers_.clear();

    std::vector<JokerId> pool;
    const bool hasShowman = ownsJoker(JokerId::J_RingMaster);
    for (int i = 0; i < totalJokerCount(); ++i) {
        JokerId id = static_cast<JokerId>(i);
        if (id == JokerId::J_Cavendish && !grosMichelExtinct_) {
            continue; // Cavendish only unlocks after Gros Michel goes extinct
        }
        if (hasShowman || !ownsJoker(id)) {
            pool.push_back(id);
        }
    }
    std::shuffle(pool.begin(), pool.end(), rng_);

    std::uniform_int_distribution<int> editionRoll(0, 999);
    const int edMult = (deckType_ == DeckType::Ghost) ? 2 : 1;
    for (int i = 0; i < 2 && i < static_cast<int>(pool.size()); ++i) {
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Joker;
        offer.jokerId = pool[i];
        const int r = editionRoll(rng_);
        if (r < 3 * edMult)       offer.edition = Edition::Negative;
        else if (r < 6 * edMult)  offer.edition = Edition::Polychrome;
        else if (r < 20 * edMult) offer.edition = Edition::Holographic;
        else if (r < 40 * edMult) offer.edition = Edition::Foil;
        else                      offer.edition = Edition::Base;
        offer.price = getJokerDef(pool[i]).cost + editionExtraCost(offer.edition);
        shopOffers_.push_back(offer);
    }

    {
        ConsumableId pid = rollRandomPlanet();
        // Nebula Deck (Telescope): Shop Planet matches most-played poker hand
        if (deckType_ == DeckType::Nebula) {
            int maxPlayed = 0;
            HandType topHand = HandType::None;
            for (size_t t = 1; t < static_cast<size_t>(HandType::Count); ++t) {
                if (t == static_cast<size_t>(HandType::RoyalFlush)) continue;
                if (handLevels_[t].timesPlayed > maxPlayed) {
                    maxPlayed = handLevels_[t].timesPlayed;
                    topHand = static_cast<HandType>(t);
                }
            }
            if (topHand != HandType::None) {
                pid = planetForHandType(topHand);
            }
        }
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Consumable;
        offer.consumableId = pid;
        offer.price = ownsJoker(JokerId::J_Astronomer) ? 0 : getConsumableDef(pid).cost;
        shopOffers_.push_back(offer);
    }

    {
        const ConsumableId tid = rollRandomTarot();
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Consumable;
        offer.consumableId = tid;
        offer.price = getConsumableDef(tid).cost;
        shopOffers_.push_back(offer);
    }

    // Zodiac Deck (Overstock + Tarot/Planet Merchant): extra consumable shop slot
    if (deckType_ == DeckType::Zodiac) {
        const bool isPlanet = (editionRoll(rng_) % 2 == 0);
        const ConsumableId cid = isPlanet ? rollRandomPlanet() : rollRandomTarot();
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Consumable;
        offer.consumableId = cid;
        offer.price = (isPlanet && ownsJoker(JokerId::J_Astronomer)) ? 0 : getConsumableDef(cid).cost;
        shopOffers_.push_back(offer);
    }
}

void GameState::enterShop() {
    phase_ = GamePhase::Shop;
    rerollCost_ = 5;
    freeRerollsLeft_ = countOwnedJokers(JokerId::J_Chaos);
    lastMessage_ = "Welcome to the Shop!";
    populateShopOffers();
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
        playedCardIdsThisAnte_.clear();
        rollBossForCurrentAnte();
        startBlind(ante_, BlindType::Small);
    }
}

void GameState::drawFixedCards(int count) {
    for (int i = 0; i < count && !drawPile_.empty(); ++i) {
        Card c = drawPile_.back();
        drawPile_.pop_back();
        c.selected = false;
        hand_.push_back(c);
    }
}

void GameState::drawUpToHandSize() {
    int targetSize = handSize_;
    if (blindInfo_.bossEffect == BossEffect::TheManacle) targetSize -= 1;
    for (const auto& j : jokers_) {
        if (j.id == JokerId::J_Juggler) targetSize += 1;
        else if (j.id == JokerId::J_Troubadour) targetSize += 2;
        else if (j.id == JokerId::J_MerryAndy) targetSize -= 1;
        else if (j.id == JokerId::J_Stuntman) targetSize -= 2;
        else if (j.id == JokerId::J_TurtleBean) targetSize += std::max(0, static_cast<int>(j.counter));
    }
    targetSize = std::max(1, targetSize);
    while (static_cast<int>(hand_.size()) < targetSize && !drawPile_.empty()) {
        Card c = drawPile_.back();
        drawPile_.pop_back();
        c.selected = false;
        hand_.push_back(c);
    }
}

bool GameState::toggleSelectCard(int handIndex) {
    if (phase_ != GamePhase::Playing) return false;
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

HandEvaluation GameState::previewSelectedHand() const {
    return evaluateHand(getSelectedCards(), extractHandEvalRules(jokers_));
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

    for (auto& j : jokers_) {
        switch (j.id) {
            case JokerId::J_GreenJoker:
                j.bonusMult += 1;
                break;
            case JokerId::J_RideTheBus:
                if (hasScoringFace) j.bonusMult = 0;
                else j.bonusMult += 1;
                break;
            case JokerId::J_Runner:
                if (handContainsStraight(eval.type)) j.bonusChips += 15;
                break;
            case JokerId::J_Square:
                if (lastPlayed_.size() == 4) j.bonusChips += 4;
                break;
            case JokerId::J_Trousers:
                if (handContainsTwoPair(eval.type)) j.bonusMult += 2;
                break;
            case JokerId::J_Wee:
                if (scoredTwos > 0) j.bonusChips += 8 * scoredTwos;
                break;
            case JokerId::J_Obelisk:
                if (isMostPlayed) j.xMultHundredths = 100;
                else j.xMultHundredths += 20;
                break;
            case JokerId::J_Vampire: {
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
                }
                break;
            }
            case JokerId::J_Hiker: {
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
                }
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
    for (auto& j : jokers_) {
        if (j.id == JokerId::J_Constellation) {
            j.xMultHundredths += 10;
        }
    }
}

void GameState::notifyCardSold(int excludeJokerIdx) {
    for (int i = 0; i < static_cast<int>(jokers_.size()); ++i) {
        if (i == excludeJokerIdx) continue;
        if (jokers_[i].id == JokerId::J_Campfire) {
            jokers_[i].xMultHundredths += 25;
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
    const HandEvaluation eval = evaluateHand(selected, extractHandEvalRules(jokers_));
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
            lastPlayed_.push_back(c);
        } else {
            remaining.push_back(c);
        }
    }
    hand_ = std::move(remaining);

    const int handsAfter = handsLeft_ - 1;
    const HandEvaluation preEval = evaluateHand(lastPlayed_, extractHandEvalRules(jokers_));
    const HandType handKey = (preEval.type == HandType::RoyalFlush) ? HandType::StraightFlush : preEval.type;
    const size_t handKeyIdx = static_cast<size_t>(handKey);
    const int probMult = 1 << std::min(countOwnedJokers(JokerId::J_Oops), 10);

    // DNA: if first hand of round has only 1 card, add a permanent copy to deck and draw it to hand
    if (handsPlayedThisRoundCount_ == 0 && lastPlayed_.size() == 1 && ownsJoker(JokerId::J_Dna)) {
        const int dnaCount = countOwnedJokers(JokerId::J_Dna);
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
    }

    // Space Joker: 1 in 4 chance (scaled by Oops! All 6s) to upgrade played poker hand level
    const int spaceCount = countOwnedJokers(JokerId::J_Space);
    if (spaceCount > 0 && preEval.type != HandType::None) {
        std::uniform_int_distribution<int> spaceRoll(1, 4);
        for (int s = 0; s < spaceCount; ++s) {
            if (spaceRoll(rng_) <= probMult) {
                upgradeHandLevel(preEval.type, 1);
            }
        }
    }

    // Vagabond: create a Tarot card if hand is played with $4 or less
    if (money_ <= 4) {
        const int vagabonds = countOwnedJokers(JokerId::J_Vagabond);
        for (int v = 0; v < vagabonds && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++v) {
            consumables_.push_back(rollRandomTarot());
        }
    }

    // To Do List: earn $4 if played poker hand matches target
    for (const auto& j : jokers_) {
        if (j.id == JokerId::J_TodoList && preEval.type != HandType::None &&
            static_cast<int32_t>(handKey) == j.targetSuitOrRank) {
            money_ += 4;
        }
    }

    // Superposition: create a Tarot card if poker hand contains an Ace and a Straight
    if (handContainsStraight(preEval.type) && ownsJoker(JokerId::J_Superposition)) {
        bool hasAce = false;
        for (int idx : preEval.scoringIndices) {
            if (lastPlayed_[idx].enhancement != Enhancement::Stone && lastPlayed_[idx].rank == Rank::Ace) {
                hasAce = true;
                break;
            }
        }
        if (hasAce) {
            const int supCount = countOwnedJokers(JokerId::J_Superposition);
            for (int s = 0; s < supCount && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++s) {
                consumables_.push_back(rollRandomTarot());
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

        // Midas Mask: all played scoring face cards become Gold cards when scored
        if (ownsJoker(JokerId::J_MidasMask)) {
            const bool pareidolia = ownsJoker(JokerId::J_Pareidolia);
            for (int idx : preEval.scoringIndices) {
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
                }
            }
        }

        // 8 Ball: 1 in 4 chance (scaled by Oops! All 6s) for each played 8 to create a Tarot card
        const int eightBalls = countOwnedJokers(JokerId::J_8Ball);
        if (eightBalls > 0) {
            std::uniform_int_distribution<int> ballRoll(1, 4);
            for (int idx : preEval.scoringIndices) {
                const Card& c = lastPlayed_[idx];
                if (!c.debuffed && c.enhancement != Enhancement::Stone && c.rank == Rank::Eight) {
                    for (int b = 0; b < eightBalls && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++b) {
                        if (ballRoll(rng_) <= probMult) {
                            consumables_.push_back(rollRandomTarot());
                        }
                    }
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

        // Reserved Parking: each face card held in hand has a 1-in-2 chance (scaled by Oops! All 6s) per held trigger to give $1
        const int parkingCount = countOwnedJokers(JokerId::J_ReservedParking);
        if (parkingCount > 0 && !hand_.empty()) {
            const bool pareidolia = ownsJoker(JokerId::J_Pareidolia);
            const int baseHeldTriggers = 1 + countHeldCardRetriggers(jokers_);
            std::uniform_int_distribution<int> coin(1, 2);
            for (const Card& hc : hand_) {
                if (hc.debuffed || hc.enhancement == Enhancement::Stone) continue;
                if (!pareidolia && !hc.isFaceCard()) continue;
                const int heldTriggers = baseHeldTriggers + (hc.seal == Seal::Red ? 1 : 0);
                for (int t = 0; t < heldTriggers; ++t) {
                    for (int p = 0; p < parkingCount; ++p) {
                        if (coin(rng_) <= probMult) {
                            money_ += 1;
                        }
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

    discardPile_.insert(discardPile_.end(), lastPlayed_.begin(), lastPlayed_.end());
    for (int gid : shatteredGlassIds) {
        destroyCardFromDeck(gid);
        lastMessage_ = "Glass card shattered!";
    }

    // Matador: earn $8 if played hand triggered the Boss Blind ability
    if (bossTriggered) {
        const int matadors = countOwnedJokers(JokerId::J_Matador);
        if (matadors > 0) {
            money_ += 8 * matadors;
        }
    }

    if (roundScore_ >= blindInfo_.targetScore) {
        phase_ = GamePhase::RoundWon;
        int ninesInDeck = 0;
        for (const Card& c : fullDeck_) {
            if (c.enhancement != Enhancement::Stone && c.rank == Rank::Nine) ++ninesInDeck;
        }
        int uniquePlanets = 0;
        for (uint32_t mask = uniquePlanetsUsedMask_; mask != 0; mask >>= 1) {
            uniquePlanets += static_cast<int>(mask & 1u);
        }

        int jokerMoney = 0;
        for (const auto& j : jokers_) {
            if (j.id == JokerId::J_Golden) jokerMoney += 4;
            else if (j.id == JokerId::J_Cloud9) jokerMoney += ninesInDeck;
            else if (j.id == JokerId::J_Rocket) jokerMoney += std::max(1, static_cast<int>(j.counter));
            else if (j.id == JokerId::J_DelayedGrat && discardsUsedThisRound_ == 0) jokerMoney += discardsLeft_ * 2;
            else if (j.id == JokerId::J_Satellite) jokerMoney += uniquePlanets;
        }
        // Gold cards held in hand at end of round earn $3 each (retriggered by Mime & Red Seal)
        // Blue Seal cards held in hand at end of round create the Planet for the final played hand
        const int baseHeldTriggers = 1 + countHeldCardRetriggers(jokers_);
        for (const Card& hc : hand_) {
            if (hc.debuffed) continue;
            const int heldTriggers = baseHeldTriggers + (hc.seal == Seal::Red ? 1 : 0);
            if (hc.enhancement == Enhancement::Gold) {
                jokerMoney += 3 * heldTriggers;
            }
            if (hc.seal == Seal::Blue && breakdown.eval.type != HandType::None) {
                const ConsumableId pid = planetForHandType(breakdown.eval.type);
                for (int t = 0; t < baseHeldTriggers; ++t) {
                    if (static_cast<int>(consumables_.size()) < maxConsumableSlots()) {
                        consumables_.push_back(pid);
                    }
                }
            }
        }
        // Anaglyph Deck: +$5 Double Tag bonus after defeating each Boss Blind
        if (deckType_ == DeckType::Anaglyph && blindType_ == BlindType::Boss) {
            jokerMoney += 5;
        }
        if (deckType_ == DeckType::Green) {
            lastPayout_ = blindInfo_.rewardMoney + handsLeft_ * 2 + discardsLeft_ + jokerMoney;
        } else {
            const int baseInterest = std::min(5, std::max(0, money_) / 5);
            const int interest = baseInterest * (1 + countOwnedJokers(JokerId::J_ToTheMoon));
            lastPayout_ = blindInfo_.rewardMoney + handsLeft_ + interest + jokerMoney;
        }
        money_ += lastPayout_;
        applyEndOfRoundJokerUpdates();
    } else if (handsLeft_ <= 0) {
        // Mr. Bones: prevents Death if chips scored are at least 25% of required chips (self-destructs)
        bool savedByBones = false;
        if (roundScore_ * 4 >= blindInfo_.targetScore) {
            for (size_t i = 0; i < jokers_.size(); ++i) {
                if (jokers_[i].id == JokerId::J_MrBones) {
                    jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(i));
                    savedByBones = true;
                    break;
                }
            }
        }
        if (savedByBones) {
            phase_ = GamePhase::RoundWon;
            lastPayout_ = blindInfo_.rewardMoney;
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

    // Burnt Joker: upgrade level of the first discarded poker hand each round
    if (isFirstDiscard && ownsJoker(JokerId::J_Burnt)) {
        const HandEvaluation discEval = evaluateHand(discarded, extractHandEvalRules(jokers_));
        if (discEval.type != HandType::None) {
            upgradeHandLevel(discEval.type, countOwnedJokers(JokerId::J_Burnt));
        }
    }

    // Trading Card: if first discard of round has only 1 card, destroy it and earn $3
    if (isFirstDiscard && discarded.size() == 1 && ownsJoker(JokerId::J_Trading)) {
        destroyCardFromDeck(discarded[0].id);
        money_ += 3 * countOwnedJokers(JokerId::J_Trading);
    }

    // Faceless Joker: earn $5 if 3 or more face cards are discarded at the same time
    const int facelessCount = countOwnedJokers(JokerId::J_Faceless);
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
        }
    }

    // Mail-In Rebate: earn $5 for each discarded card matching target rank
    for (const auto& j : jokers_) {
        if (j.id == JokerId::J_Mail) {
            for (const Card& dc : discarded) {
                if (dc.enhancement != Enhancement::Stone && static_cast<int32_t>(dc.rank) == j.targetSuitOrRank) {
                    money_ += 5;
                }
            }
        }
    }

    // Purple Seal: create a random Tarot card when discarded (must have room)
    for (const Card& dc : discarded) {
        if (!dc.debuffed && dc.seal == Seal::Purple &&
            static_cast<int>(consumables_.size()) < maxConsumableSlots()) {
            consumables_.push_back(rollRandomTarot());
        }
    }

    // Update discard-triggered scaling/decaying Jokers
    const int discardedCount = static_cast<int>(discarded.size());
    for (size_t i = 0; i < jokers_.size(); ) {
        auto& j = jokers_[i];
        bool destroy = false;
        switch (j.id) {
            case JokerId::J_GreenJoker:
                j.bonusMult = std::max<int32_t>(0, j.bonusMult - 1);
                break;
            case JokerId::J_Ramen:
                j.xMultHundredths -= discardedCount;
                if (j.xMultHundredths <= 100) {
                    destroy = true;
                    lastMessage_ = "Ramen eaten!";
                }
                break;
            case JokerId::J_Castle:
                for (const Card& dc : discarded) {
                    if (dc.enhancement != Enhancement::Stone &&
                        (dc.enhancement == Enhancement::Wild ||
                         static_cast<int>(dc.suit) == j.targetSuitOrRank)) {
                        j.bonusChips += 3;
                    }
                }
                break;
            case JokerId::J_HitTheRoad:
                for (const Card& dc : discarded) {
                    if (dc.enhancement != Enhancement::Stone && dc.rank == Rank::Jack) {
                        j.xMultHundredths += 50;
                    }
                }
                break;
            case JokerId::J_Yorick:
                for (int k = 0; k < discardedCount; ++k) {
                    --j.counter;
                    if (j.counter <= 0) {
                        j.xMultHundredths += 100;
                        j.counter = 23;
                    }
                }
                break;
            default:
                break;
        }
        if (destroy) {
            jokers_.erase(jokers_.begin() + static_cast<std::ptrdiff_t>(i));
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
    int slots = kMaxJokers;
    if (deckType_ == DeckType::Black) slots += 1;
    else if (deckType_ == DeckType::Painted) slots -= 1;
    for (const auto& j : jokers_) {
        if (j.edition == Edition::Negative) ++slots;
    }
    return std::max(1, slots);
}

int GameState::maxConsumableSlots() const {
    int slots = kMaxConsumables;
    if (deckType_ == DeckType::Magic) slots += 1;
    else if (deckType_ == DeckType::Nebula) slots -= 1;
    return std::max(1, slots);
}

bool GameState::addJoker(JokerId id, Edition edition) {
    const int effectiveMax = maxJokerSlots() + (edition == Edition::Negative ? 1 : 0);
    if (static_cast<int>(jokers_.size()) >= effectiveMax) return false;
    jokers_.push_back(JokerInstance{id, edition});
    return true;
}

bool GameState::addConsumable(ConsumableId id) {
    if (static_cast<int>(consumables_.size()) >= maxConsumableSlots()) return false;
    consumables_.push_back(id);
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
    for (auto& j : jokers_) {
        if (j.id == JokerId::J_Hologram) {
            j.xMultHundredths += 25;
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

    const bool isFace = (destroyed.enhancement != Enhancement::Stone && destroyed.isFaceCard());
    const bool isGlass = (destroyed.enhancement == Enhancement::Glass);
    for (auto& j : jokers_) {
        if (j.id == JokerId::J_Caino && isFace) {
            j.xMultHundredths += 100;
        } else if (j.id == JokerId::J_Glass && isGlass) {
            j.xMultHundredths += 75;
        }
    }
    return true;
}

void GameState::notifyBoosterPackSkipped() {
    for (auto& j : jokers_) {
        if (j.id == JokerId::J_RedCard) {
            j.bonusMult += 3;
        }
    }
}

void GameState::notifyLuckyCardTriggered() {
    for (auto& j : jokers_) {
        if (j.id == JokerId::J_LuckyCat) {
            j.xMultHundredths += 25;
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
    nextCardId_ = 1;
    for (const Card& c : fullDeck_) {
        if (c.id >= nextCardId_) nextCardId_ = c.id + 1;
    }
    lastPlayed_.clear();
    lastBreakdown_ = ScoreBreakdown{};
    lastMessage_.clear();
    blindInfo_ = (blindType_ == BlindType::Boss)
        ? createBlindInfo(ante_, blindType_, currentAnteBoss_)
        : createBlindInfo(ante_, blindType_);
    if (deckType_ == DeckType::Plasma) blindInfo_.targetScore *= 2;
    if (ownsJoker(JokerId::J_Chicot) && blindInfo_.bossEffect != BossEffect::None) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled by Chicot!";
    }
    if (verdantLeafCleared_ && blindInfo_.bossEffect == BossEffect::VerdantLeaf) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled!";
    }
}

int GameState::minAllowedMoney() const {
    return -20 * countOwnedJokers(JokerId::J_CreditCard);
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
        const int effectiveMax = maxJokerSlots() + (offer.edition == Edition::Negative ? 1 : 0);
        if (static_cast<int>(jokers_.size()) >= effectiveMax) {
            lastMessage_ = "Joker slots full!";
            return false;
        }
        money_ -= offer.price;
        offer.sold = true;
        jokers_.push_back(JokerInstance{offer.jokerId, offer.edition});
        lastMessage_ = std::string("Bought ") + getJokerDef(offer.jokerId).name + "!";
        return true;
    } else {
        const ConsumableDef& def = getConsumableDef(offer.consumableId);
        if (def.kind == ConsumableKind::Planet &&
            static_cast<int>(consumables_.size()) >= maxConsumableSlots()) {
            money_ -= offer.price;
            offer.sold = true;
            upgradeHandLevel(def.targetHand, 1);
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
        consumables_.push_back(offer.consumableId);
        lastMessage_ = std::string("Bought ") + def.name + "!";
        return true;
    }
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
    for (auto& j : jokers_) {
        if (j.id == JokerId::J_Flash) {
            j.bonusMult += 2;
        }
    }
    populateShopOffers();
    lastMessage_ = "Shop rerolled!";
    return true;
}

bool GameState::sellJoker(int jokerIdx) {
    if (jokerIdx < 0 || jokerIdx >= static_cast<int>(jokers_.size())) return false;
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

    // Luchador: selling disables the current Boss Blind
    if (sold.id == JokerId::J_Luchador && phase_ == GamePhase::Playing &&
        blindInfo_.bossEffect != BossEffect::None) {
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

    if (sold.id == JokerId::J_Invisible && sold.counter >= 2 &&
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
    return true;
}

bool GameState::moveJokerRight(int jokerIdx) {
    if (jokerIdx < 0 || jokerIdx + 1 >= static_cast<int>(jokers_.size())) return false;
    std::swap(jokers_[jokerIdx], jokers_[jokerIdx + 1]);
    return true;
}

bool GameState::sellConsumable(int consIdx) {
    if (consIdx < 0 || consIdx >= static_cast<int>(consumables_.size())) return false;
    const char* name = getConsumableDef(consumables_[consIdx]).name;
    consumables_.erase(consumables_.begin() + consIdx);
    money_ += 1;
    notifyCardSold(-1);
    lastMessage_ = std::string("Sold ") + name + " (+$1)";
    return true;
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
        upgradeHandLevel(def.targetHand, 1);
        notifyPlanetUsed(id);
        recordUsed(id);
        const HandLevel& hl = handLevels_[static_cast<size_t>(def.targetHand)];
        consumables_.erase(consumables_.begin() + consIdx);
        lastMessage_ = std::string(def.name) + ": " + handTypeName(def.targetHand) +
                       " -> Lvl " + std::to_string(hl.level) + "!";
        return true;
    }

    if (id == ConsumableId::TheHermit) {
        const int gain = std::min(20, money_);
        money_ += gain;
        ++tarotsUsedThisRun_;
        recordUsed(id);
        consumables_.erase(consumables_.begin() + consIdx);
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
        consumables_.erase(consumables_.begin() + consIdx);
        lastMessage_ = "Temperance: +$" + std::to_string(gain) + "!";
        return true;
    }

    if (id == ConsumableId::TheFool) {
        if (!hasLastUsedConsumable_) {
            lastMessage_ = "No Tarot or Planet used yet!";
            return false;
        }
        ++tarotsUsedThisRun_;
        consumables_.erase(consumables_.begin() + consIdx);
        if (static_cast<int>(consumables_.size()) < maxConsumableSlots()) {
            consumables_.push_back(lastUsedConsumable_);
        }
        lastMessage_ = std::string("The Fool created ") + getConsumableDef(lastUsedConsumable_).name + "!";
        return true;
    }

    if (id == ConsumableId::TheHighPriestess) {
        ++tarotsUsedThisRun_;
        recordUsed(id);
        consumables_.erase(consumables_.begin() + consIdx);
        int created = 0;
        for (int k = 0; k < 2 && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++k) {
            consumables_.push_back(rollRandomPlanet());
            ++created;
        }
        lastMessage_ = "High Priestess: created " + std::to_string(created) + " Planet(s)!";
        return true;
    }

    if (id == ConsumableId::TheEmperor) {
        ++tarotsUsedThisRun_;
        recordUsed(id);
        consumables_.erase(consumables_.begin() + consIdx);
        int created = 0;
        for (int k = 0; k < 2 && static_cast<int>(consumables_.size()) < maxConsumableSlots(); ++k) {
            consumables_.push_back(rollRandomTarot());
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
        consumables_.erase(consumables_.begin() + consIdx);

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
        std::vector<JokerId> pool;
        for (int i = 0; i < totalJokerCount(); ++i) {
            JokerId jid = static_cast<JokerId>(i);
            if (jid == JokerId::J_Cavendish && !grosMichelExtinct_) continue;
            if (!ownsJoker(jid)) pool.push_back(jid);
        }
        if (pool.empty()) return false;
        ++tarotsUsedThisRun_;
        recordUsed(id);
        consumables_.erase(consumables_.begin() + consIdx);

        std::uniform_int_distribution<size_t> dist(0, pool.size() - 1);
        JokerId chosen = pool[dist(rng_)];
        jokers_.push_back(JokerInstance{chosen});
        lastMessage_ = std::string("Judgement created ") + getJokerDef(chosen).name + "!";
        return true;
    }

    if (phase_ != GamePhase::Playing) {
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
        hand_[rightIdx].selected = false;
        for (Card& dc : fullDeck_) {
            if (dc.id == preservedId) {
                dc = left;
                break;
            }
        }
        ++tarotsUsedThisRun_;
        recordUsed(id);
        consumables_.erase(consumables_.begin() + consIdx);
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
        consumables_.erase(consumables_.begin() + consIdx);
        lastMessage_ = "The Hanged Man: destroyed " + std::to_string(idsToDestroy.size()) + " card(s)!";
        return true;
    }

    if (id == ConsumableId::Strength) {
        int count = 0;
        for (Card& c : hand_) {
            if (c.selected) {
                const int nextRank = (static_cast<int>(c.rank) + 1) % 13;
                c.rank = static_cast<Rank>(nextRank);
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
        consumables_.erase(consumables_.begin() + consIdx);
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
                c.debuffed = isCardDebuffedByBlind(c, blindInfo_, ownsJoker(JokerId::J_Pareidolia), ownsJoker(JokerId::J_Smeared));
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
        consumables_.erase(consumables_.begin() + consIdx);
        lastMessage_ = std::string(def.name) + ": converted " + std::to_string(count) + " card(s)!";
        return true;
    }

    int enhancedCount = 0;
    for (Card& c : hand_) {
        if (c.selected) {
            c.enhancement = def.targetEnhancement;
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
    consumables_.erase(consumables_.begin() + consIdx);
    lastMessage_ = std::string(def.name) + ": enhanced " + std::to_string(enhancedCount) + " card(s)!";
    return true;
}

} // namespace balatro
