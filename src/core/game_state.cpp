#include "game_state.hpp"

#include <algorithm>
#include <array>

namespace balatro {

namespace {
constexpr std::array<DeckDef, static_cast<size_t>(DeckType::Count)> kDeckDefs = {{
    {DeckType::Red,    "Red Deck",    "+1 discard every round",                              0, 0},
    {DeckType::Blue,   "Blue Deck",   "+1 hand every round",                                 0, 2},
    {DeckType::Yellow, "Yellow Deck", "Start with extra $10",                                1, 2},
    {DeckType::Green,  "Green Deck",  "+$2 per remaining Hand, +$1 per Discard, no interest",2, 2},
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
    fullDeck_.reserve(52);
    int nextId = 1;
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

void GameState::startNewRun(uint32_t seed, DeckType deck, bool goToBlindSelect) {
    rng_.seed(seed);
    deckType_ = deck;
    handLevels_ = createDefaultHandLevels();
    jokers_.clear();
    consumables_.clear();
    shopOffers_.clear();
    lastMessage_.clear();

    maxHands_ = (deck == DeckType::Blue) ? 5 : 4;
    maxDiscards_ = (deck == DeckType::Red) ? 4 : 3;
    handSize_ = 8;
    money_ = (deck == DeckType::Yellow) ? 14 : 4;
    roundNumber_ = 1;
    rerollCost_ = 5;
    sortMode_ = SortMode::ByRank;
    buildStandardDeck();

    if (goToBlindSelect) {
        ante_ = 1;
        blindType_ = BlindType::Small;
        blindInfo_ = createBlindInfo(ante_, blindType_);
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

void GameState::startBlind(int ante, BlindType type) {
    ante_ = ante < 1 ? 1 : ante;
    blindType_ = type;
    blindInfo_ = createBlindInfo(ante_, blindType_);

    // Chicot disables Boss Blind special effect
    if (ownsJoker(JokerId::J_Chicot) && blindInfo_.bossEffect != BossEffect::None) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled by Chicot!";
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
    roundScore_ = 0;
    lastPayout_ = 0;
    phase_ = GamePhase::Playing;
    lastPlayed_.clear();
    lastBreakdown_ = ScoreBreakdown{};
    lastMessage_.clear();

    drawPile_ = fullDeck_;
    for (Card& c : drawPile_) {
        c.selected = false;
        c.debuffed = isCardDebuffedByBlind(c, blindInfo_);
    }
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);

    hand_.clear();
    discardPile_.clear();
    drawUpToHandSize();
    sortHand(sortMode_);
}

void GameState::openBlindSelectForNext() {
    ++roundNumber_;
    if (blindType_ == BlindType::Small) {
        blindType_ = BlindType::Big;
    } else if (blindType_ == BlindType::Big) {
        blindType_ = BlindType::Boss;
    } else {
        ++ante_;
        blindType_ = BlindType::Small;
    }
    blindInfo_ = createBlindInfo(ante_, blindType_);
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
    lastMessage_ = "Skipped Blind! +$5 Tag Bonus";
    if (blindType_ == BlindType::Small) {
        blindType_ = BlindType::Big;
    } else if (blindType_ == BlindType::Big) {
        blindType_ = BlindType::Boss;
    }
    blindInfo_ = createBlindInfo(ante_, blindType_);
    return true;
}

bool GameState::ownsJoker(JokerId id) const {
    for (const auto& j : jokers_) {
        if (j.id == id) return true;
    }
    return false;
}

void GameState::populateShopOffers() {
    shopOffers_.clear();

    std::vector<JokerId> pool;
    for (int i = 0; i < totalJokerCount(); ++i) {
        JokerId id = static_cast<JokerId>(i);
        if (!ownsJoker(id)) {
            pool.push_back(id);
        }
    }
    std::shuffle(pool.begin(), pool.end(), rng_);

    for (int i = 0; i < 2 && i < static_cast<int>(pool.size()); ++i) {
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Joker;
        offer.jokerId = pool[i];
        offer.price = getJokerDef(pool[i]).cost;
        shopOffers_.push_back(offer);
    }

    {
        std::uniform_int_distribution<int> dist(0, planetCount() - 1);
        ConsumableId pid = static_cast<ConsumableId>(planetStartIndex() + dist(rng_));
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Consumable;
        offer.consumableId = pid;
        offer.price = getConsumableDef(pid).cost;
        shopOffers_.push_back(offer);
    }

    {
        std::uniform_int_distribution<int> dist(0, tarotCount() - 1);
        ConsumableId tid = static_cast<ConsumableId>(tarotStartIndex() + dist(rng_));
        ShopOffer offer{};
        offer.type = ShopOffer::Type::Consumable;
        offer.consumableId = tid;
        offer.price = getConsumableDef(tid).cost;
        shopOffers_.push_back(offer);
    }
}

void GameState::enterShop() {
    phase_ = GamePhase::Shop;
    rerollCost_ = 5;
    lastMessage_ = "Welcome to the Shop!";
    populateShopOffers();
}

void GameState::advanceToNextBlind() {
    ++roundNumber_;
    if (blindType_ == BlindType::Small) {
        startBlind(ante_, BlindType::Big);
    } else if (blindType_ == BlindType::Big) {
        startBlind(ante_, BlindType::Boss);
    } else {
        startBlind(ante_ + 1, BlindType::Small);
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
        c.selected = false;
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
    return evaluateHand(getSelectedCards());
}

ScoreBreakdown GameState::previewSelectedScore() const {
    return calculateHandScore(getSelectedCards(), handLevels_, jokers_,
                              std::max(0, handsLeft_ - 1), discardsLeft_);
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
    ScoreBreakdown breakdown = calculateHandScore(lastPlayed_, handLevels_, jokers_,
                                                  handsAfter, discardsLeft_);
    lastBreakdown_ = breakdown;

    if (breakdown.eval.type != HandType::None) {
        const HandType key = (breakdown.eval.type == HandType::RoyalFlush)
            ? HandType::StraightFlush
            : breakdown.eval.type;
        handLevels_[static_cast<size_t>(key)].timesPlayed++;
    }

    roundScore_ += breakdown.totalScore;
    --handsLeft_;

    discardPile_.insert(discardPile_.end(), lastPlayed_.begin(), lastPlayed_.end());

    if (roundScore_ >= blindInfo_.targetScore) {
        phase_ = GamePhase::RoundWon;
        int jokerMoney = 0;
        for (const auto& j : jokers_) {
            if (j.id == JokerId::J_Golden) jokerMoney += 4;
            else if (j.id == JokerId::J_Cloud9) jokerMoney += 4;
            else if (j.id == JokerId::J_Rocket) jokerMoney += 3;
        }
        if (deckType_ == DeckType::Green) {
            lastPayout_ = blindInfo_.rewardMoney + handsLeft_ * 2 + discardsLeft_ + jokerMoney;
        } else {
            const int interest = std::min(5, money_ / 5);
            lastPayout_ = blindInfo_.rewardMoney + handsLeft_ + interest + jokerMoney;
        }
        money_ += lastPayout_;
    } else if (handsLeft_ <= 0) {
        phase_ = GamePhase::GameOver;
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
        drawUpToHandSize();
        sortHand(sortMode_);
    }

    return breakdown;
}

bool GameState::discardSelectedHand() {
    if (!canDiscard()) {
        return false;
    }

    std::vector<Card> remaining;
    remaining.reserve(hand_.size());
    for (Card& c : hand_) {
        if (c.selected) {
            c.selected = false;
            discardPile_.push_back(c);
        } else {
            remaining.push_back(c);
        }
    }
    hand_ = std::move(remaining);
    --discardsLeft_;

    drawUpToHandSize();
    sortHand(sortMode_);
    return true;
}

void GameState::upgradeHandLevel(HandType type, int delta) {
    if (type == HandType::None || type == HandType::Count) return;
    const HandType key = (type == HandType::RoyalFlush) ? HandType::StraightFlush : type;
    handLevels_[static_cast<size_t>(key)].level += delta;
}

bool GameState::addJoker(JokerId id) {
    if (static_cast<int>(jokers_.size()) >= kMaxJokers) return false;
    jokers_.push_back(JokerInstance{id});
    return true;
}

bool GameState::addConsumable(ConsumableId id) {
    if (static_cast<int>(consumables_.size()) >= kMaxConsumables) return false;
    consumables_.push_back(id);
    return true;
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
    lastPlayed_.clear();
    lastBreakdown_ = ScoreBreakdown{};
    lastMessage_.clear();
    blindInfo_ = createBlindInfo(ante_, blindType_);
    if (ownsJoker(JokerId::J_Chicot) && blindInfo_.bossEffect != BossEffect::None) {
        blindInfo_.bossEffect = BossEffect::None;
        blindInfo_.description = "Disabled by Chicot!";
    }
}

bool GameState::buyShopOffer(int offerIdx) {
    if (phase_ != GamePhase::Shop) return false;
    if (offerIdx < 0 || offerIdx >= static_cast<int>(shopOffers_.size())) return false;

    ShopOffer& offer = shopOffers_[offerIdx];
    if (offer.sold) return false;
    if (money_ < offer.price) {
        lastMessage_ = "Not enough money!";
        return false;
    }

    if (offer.type == ShopOffer::Type::Joker) {
        if (static_cast<int>(jokers_.size()) >= kMaxJokers) {
            lastMessage_ = "Joker slots full (5/5)!";
            return false;
        }
        money_ -= offer.price;
        offer.sold = true;
        jokers_.push_back(JokerInstance{offer.jokerId});
        lastMessage_ = std::string("Bought ") + getJokerDef(offer.jokerId).name + "!";
        return true;
    } else {
        const ConsumableDef& def = getConsumableDef(offer.consumableId);
        if (def.kind == ConsumableKind::Planet &&
            static_cast<int>(consumables_.size()) >= kMaxConsumables) {
            money_ -= offer.price;
            offer.sold = true;
            upgradeHandLevel(def.targetHand, 1);
            lastMessage_ = std::string(def.name) + ": " + handTypeName(def.targetHand) + " leveled up!";
            return true;
        }
        if (static_cast<int>(consumables_.size()) >= kMaxConsumables) {
            lastMessage_ = "Item slots full (2/2)!";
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
    if (money_ < rerollCost_) {
        lastMessage_ = "Need $" + std::to_string(rerollCost_) + " to reroll!";
        return false;
    }
    money_ -= rerollCost_;
    ++rerollCost_;
    populateShopOffers();
    lastMessage_ = "Shop rerolled!";
    return true;
}

bool GameState::sellJoker(int jokerIdx) {
    if (jokerIdx < 0 || jokerIdx >= static_cast<int>(jokers_.size())) return false;
    const int val = jokers_[jokerIdx].sellValue();
    const char* name = jokers_[jokerIdx].def().name;
    jokers_.erase(jokers_.begin() + jokerIdx);
    money_ += val;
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
    lastMessage_ = std::string("Sold ") + name + " (+$1)";
    return true;
}

bool GameState::useConsumable(int consIdx) {
    if (consIdx < 0 || consIdx >= static_cast<int>(consumables_.size())) return false;

    const ConsumableId id = consumables_[consIdx];
    const ConsumableDef& def = getConsumableDef(id);

    if (def.kind == ConsumableKind::Planet) {
        upgradeHandLevel(def.targetHand, 1);
        const HandLevel& hl = handLevels_[static_cast<size_t>(def.targetHand)];
        consumables_.erase(consumables_.begin() + consIdx);
        lastMessage_ = std::string(def.name) + ": " + handTypeName(def.targetHand) +
                       " -> Lvl " + std::to_string(hl.level) + "!";
        return true;
    }

    if (id == ConsumableId::TheHermit) {
        const int gain = std::min(20, money_);
        money_ += gain;
        consumables_.erase(consumables_.begin() + consIdx);
        lastMessage_ = "The Hermit: +$" + std::to_string(gain) + "!";
        return true;
    }

    if (id == ConsumableId::Temperance) {
        int sum = 0;
        for (const auto& j : jokers_) sum += j.sellValue();
        const int gain = std::min(50, sum);
        money_ += gain;
        consumables_.erase(consumables_.begin() + consIdx);
        lastMessage_ = "Temperance: +$" + std::to_string(gain) + "!";
        return true;
    }

    if (phase_ != GamePhase::Playing) {
        lastMessage_ = "Use during a Blind on selected cards!";
        return false;
    }

    const int sel = selectedCount();
    if (sel < 1 || sel > def.maxSelect) {
        lastMessage_ = "Select 1-" + std::to_string(def.maxSelect) + " card(s) first!";
        return false;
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

    consumables_.erase(consumables_.begin() + consIdx);
    lastMessage_ = std::string(def.name) + ": enhanced " + std::to_string(enhancedCount) + " card(s)!";
    return true;
}

} // namespace balatro
