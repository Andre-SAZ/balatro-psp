#pragma once

#include "blind.hpp"
#include "card.hpp"
#include "consumable.hpp"
#include "joker.hpp"
#include "poker_hand.hpp"

#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace balatro {

enum class GamePhase : uint8_t {
    MainMenu = 0,
    DeckSelect,
    Collection,
    BlindSelect,
    Playing,
    RoundWon,
    Shop,
    BoosterPack,
    Victory,
    GameOver
};

enum class DeckType : uint8_t {
    Red = 0,
    Blue,
    Yellow,
    Green,
    Black,
    Magic,
    Nebula,
    Ghost,
    Abandoned,
    Checkered,
    Zodiac,
    Painted,
    Anaglyph,
    Plasma,
    Erratic,
    Count
};

struct DeckDef {
    DeckType type;
    const char* name;
    const char* description;
    int spriteCol; // In enhancers.png
    int spriteRow;
};

const DeckDef& getDeckDef(DeckType type);

enum class StakeId : uint8_t {
    White = 0,
    Red,
    Green,
    Black,
    Blue,
    Purple,
    Orange,
    Gold,
    Count
};

struct StakeDef {
    StakeId id;
    const char* name;
    const char* description;
    int chipCol; // In chips.png (5x2 grid, 20x20)
    int chipRow;
};

const StakeDef& getStakeDef(StakeId stake);

enum class ChallengeId : uint8_t {
    None = 0,
    TheOmelette,       // 1. Start with 5 Eggs, no Blind rewards or interest
    FifteenMinuteCity, // 2. Start with Eternal Ride the Bus + Shortcut
    RichGetRicher,     // 3. Start with $100 + Seed Money + Money Tree + Eternal Bull
    OnAKnifeEdge,      // 4. Start with Eternal Ceremonial Dagger, Green Stake scaling
    XRayVision,        // 5. 1 in 4 cards drawn face down
    MadWorld,          // 6. Start with Eternal Madness + Pareidolia + Business Card
    LuxuryTax,         // 7. Hand size -1 per $5 held (starts at 10 hand size)
    NonPerishable,     // 8. All Jokers are Eternal, start with $10
    Medusa,            // 9. All face cards start as Stone; Eternal Marble Joker
    DoubleOrNothing,   // 10. All cards have Red Seals, but become debuffed after play
    Typecast,          // 11. After Ante 4 Boss, all Jokers become Eternal & 0 Joker slots
    Inflation,         // 12. Permanently +$1 to all Shop prices on every purchase; Credit Card
    BramPoker,         // 13. Eternal Vampire, Magic Trick + Illusion, Empress + Emperor, no Shop Jokers
    Fragile,           // 14. Entire 52-card deck is Glass cards
    Monolith,          // 15. Start with Eternal Marble Joker + Eternal Obelisk
    BlastOff,          // 16. 2 Hands, 2 Discards, 4 Joker slots, Eternal Constellation + Rocket + Planet Vouchers
    FiveCardDraw,      // 17. 5 Hand Size, 6 Discards, 7 Joker slots, Card Sharp + Joker
    GoldenNeedle,      // 18. 1 Hand, 6 Discards, $11, Credit Card, Discards cost $1 each
    Cruelty,           // 19. Small & Big Blinds give no reward money; 3 Joker slots
    Jokerless,         // 20. 0 Joker slots, no Jokers in Shop
    Count
};

struct ChallengeDef {
    ChallengeId id;
    const char* name;
    const char* description;
};

const ChallengeDef& getChallengeDef(ChallengeId challenge);

// One line of the end-of-round Cash Out breakdown (e.g. "Blind Reward" +$5)
struct PayoutLine {
    std::string label;
    int amount = 0;
};

enum class SortMode : uint8_t {
    ByRank = 0,
    BySuit
};

struct ShopOffer {
    enum class Type : uint8_t {
        Joker = 0,
        Consumable = 1
    };

    Type type = Type::Joker;
    JokerId jokerId = JokerId::Joker;
    Edition edition = Edition::Base;
    bool eternal = false;
    bool perishable = false;
    bool rental = false;
    ConsumableId consumableId = ConsumableId::Pluto;
    int price = 0;
    bool sold = false;
};

struct BoosterPackOffer {
    BoosterPackType type = BoosterPackType::Arcana;
    int price = 4;
    bool sold = false;
};

struct PackChoice {
    enum class Kind : uint8_t {
        Consumable = 0,
        Joker,
        PlayingCard
    };
    Kind kind = Kind::Consumable;
    ConsumableId consumableId = ConsumableId::Pluto;
    JokerId jokerId = JokerId::Joker;
    Edition edition = Edition::Base;
    bool eternal = false;
    bool perishable = false;
    bool rental = false;
    Card card{};
    bool picked = false;
};

class GameState {
public:
    static constexpr int kMaxSelectedCards = 5;
    static constexpr int kMaxJokers = 5;
    static constexpr int kMaxConsumables = 2;

    GameState();

    void setPhase(GamePhase phase) { phase_ = phase; }

    void startNewRun(uint32_t seed, DeckType deck = DeckType::Red, bool goToBlindSelect = false,
                     StakeId stake = StakeId::White, ChallengeId challenge = ChallengeId::None,
                     const std::string& seedText = "");
    void continueEndless();

    static uint32_t hashSeedText(const std::string& text);
    static std::string formatSeedFromUint(uint32_t seed);
    void startBlind(int ante, BlindType type);
    void startBlind(int ante, BlindType type, BossEffect forcedBoss);
    void openBlindSelectForNext();
    void startSelectedBlind();
    bool skipCurrentBlind();
    void enterShop();
    void advanceToNextBlind();

    bool toggleSelectCard(int handIndex);
    void clearSelection();
    int selectedCount() const;
    std::vector<Card> getSelectedCards() const;

    void sortHand(SortMode mode);
    bool moveHandCardLeft(int handIndex);
    bool moveHandCardRight(int handIndex);

    HandEvaluation previewSelectedHand() const;
    ScoreBreakdown previewSelectedScore() const;

    bool canPlay() const;
    bool canDiscard() const;

    ScoreBreakdown playSelectedHand();
    bool discardSelectedHand();

    void upgradeHandLevel(HandType type, int delta = 1);

    // Shop, Voucher, Booster Pack, Joker, and Consumable actions
    bool buyShopOffer(int offerIdx);
    bool canBuyAndUseShopOffer(int offerIdx) const;
    bool buyAndUseShopOffer(int offerIdx);
    bool buyShopVoucher();
    bool buyBoosterPack(int packIdx);
    bool pickPackChoice(int choiceIdx);
    void skipBoosterPack();
    bool rerollShop();
    bool sellJoker(int jokerIdx);
    bool moveJokerLeft(int jokerIdx);
    bool moveJokerRight(int jokerIdx);
    bool sellConsumable(int consIdx);
    bool moveConsumableLeft(int consIdx);
    bool moveConsumableRight(int consIdx);
    bool canUseConsumableId(ConsumableId id) const;
    bool canUseConsumable(int consIdx) const;
    bool useConsumable(int consIdx);

    bool ownsVoucher(VoucherId id) const;
    int ownedVoucherCount() const;
    int shopVoucherPrice() const;

    bool addJoker(JokerId id, Edition edition = Edition::Base);
    bool addConsumable(ConsumableId id);
    int maxJokerSlots() const;
    int maxConsumableSlots() const;
    void addCardToDeck(Card card, bool alsoAddToDrawPile = false);
    bool destroyCardFromDeck(int cardId);
    void notifyBoosterPackSkipped();
    void notifyLuckyCardTriggered();

    struct Snapshot {
        GamePhase phase = GamePhase::BlindSelect;
        DeckType deckType = DeckType::Red;
        SortMode sortMode = SortMode::ByRank;
        int ante = 1;
        BlindType blindType = BlindType::Small;
        int roundNumber = 1;
        int maxHands = 4;
        int maxDiscards = 3;
        int handSize = 8;
        int handsLeft = 4;
        int discardsLeft = 3;
        int64_t roundScore = 0;
        int money = 4;
        int lastPayout = 0;
        int rerollCost = 5;
        HandLevelTable handLevels{};
        std::vector<Card> fullDeck;
        std::vector<Card> drawPile;
        std::vector<Card> hand;
        std::vector<Card> discardPile;
        std::vector<JokerInstance> jokers;
        std::vector<ConsumableId> consumables;
        std::vector<ShopOffer> shopOffers;

        // Run-level tracking for scaling/extinction Jokers & The Fool
        bool grosMichelExtinct = false;
        int tarotsUsedThisRun = 0;
        int blindsSkippedThisRun = 0;
        int discardsUsedThisRound = 0;
        uint32_t uniquePlanetsUsedMask = 0;
        uint16_t handsPlayedThisRoundMask = 0;
        bool hasLastUsedConsumable = false;
        ConsumableId lastUsedConsumable = ConsumableId::Pluto;

        // Boss Blind progression & per-round state
        BossEffect currentAnteBoss = BossEffect::TheHook;
        uint32_t usedBossMask = 0;
        HandType mouthLockedHand = HandType::None;
        int disabledJokerIndex = -1;
        int forcedSelectedCardId = -1;
        bool verdantLeafCleared = false;
        std::vector<int> playedCardIdsThisAnte;

        // Vouchers & Booster Packs
        uint32_t ownedVouchersMask = 0;
        bool hasShopVoucher = true;
        VoucherId shopVoucherId = VoucherId::Overstock;
        bool shopVoucherSold = false;
        std::vector<BoosterPackOffer> shopPacks;

        // Skip Tags
        SkipTagId smallBlindTag = SkipTagId::Investment;
        SkipTagId bigBlindTag = SkipTagId::Charm;
        std::vector<SkipTagId> pendingTags;

        // Stakes & Challenges
        StakeId stake = StakeId::White;
        ChallengeId challenge = ChallengeId::None;

        // Seeded runs & Endless Mode
        uint32_t seed = 0;
        std::string seedText;
        bool endlessMode = false;

        // v10 extended persistence
        std::vector<uint8_t> consumableNegative;
        int inflationExtraCost = 0;
        int roundBonusHandSize = 0;
        int handsPlayedThisRoundCount = 0;
        int freeRerollsLeft = 0;
        bool bossDisabledByLuchador = false;
        bool isSeeded = false;
        GamePhase packReturnPhase = GamePhase::Shop;
        uint8_t skippedBlindsMask = 0;
    };

    void restoreFromSnapshot(const Snapshot& snap);

    // Read-only state accessors
    const std::vector<Card>& fullDeck() const { return fullDeck_; }
    const std::vector<Card>& drawPile() const { return drawPile_; }
    const std::vector<Card>& hand() const { return hand_; }
    const std::vector<Card>& discardPile() const { return discardPile_; }
    const std::vector<Card>& lastPlayedCards() const { return lastPlayed_; }
    const ScoreBreakdown& lastScoreBreakdown() const { return lastBreakdown_; }
    const HandLevelTable& handLevels() const { return handLevels_; }
    const BlindInfo& blindInfo() const { return blindInfo_; }

    const std::vector<JokerInstance>& jokers() const { return jokers_; }
    const std::vector<ConsumableId>& consumables() const { return consumables_; }
    const std::vector<uint8_t>& consumableNegative() const { return consumableNegative_; }
    bool isConsumableNegative(int idx) const {
        return idx >= 0 && idx < static_cast<int>(consumableNegative_.size()) && consumableNegative_[idx] != 0;
    }
    const std::vector<ShopOffer>& shopOffers() const { return shopOffers_; }
    const std::vector<BoosterPackOffer>& shopPacks() const { return shopPacks_; }
    bool hasShopVoucher() const { return hasShopVoucher_; }
    VoucherId shopVoucherId() const { return shopVoucherId_; }
    bool shopVoucherSold() const { return shopVoucherSold_; }
    uint32_t ownedVouchersMask() const { return ownedVouchersMask_; }
    BoosterPackType activePackType() const { return activePackType_; }
    int packPicksRemaining() const { return packPicksRemaining_; }
    const std::vector<PackChoice>& packChoices() const { return packChoices_; }
    GamePhase packReturnPhase() const { return packReturnPhase_; }
    bool packHasHand() const;
    bool lastPickUsedConsumable() const { return lastPickUsedConsumable_; }
    SkipTagId smallBlindTag() const { return smallBlindTag_; }
    SkipTagId bigBlindTag() const { return bigBlindTag_; }
    const std::vector<SkipTagId>& pendingTags() const { return pendingTags_; }
    int rerollCost() const { return freeRerollsLeft_ > 0 ? 0 : rerollCost_; }
    int rawRerollCost() const { return rerollCost_; }
    int freeRerollsLeft() const { return freeRerollsLeft_; }
    int inflationExtraCost() const { return inflationExtraCost_; }
    int roundBonusHandSize() const { return roundBonusHandSize_; }
    int handsPlayedThisRoundCount() const { return handsPlayedThisRoundCount_; }
    bool bossDisabledByLuchador() const { return bossDisabledByLuchador_; }
    bool isSeeded() const { return isSeeded_; }
    uint8_t skippedBlindsMask() const { return skippedBlindsMask_; }
    int minAllowedMoney() const;
    const std::string& lastMessage() const { return lastMessage_; }

    GamePhase phase() const { return phase_; }
    DeckType deckType() const { return deckType_; }
    StakeId stake() const { return stake_; }
    ChallengeId challenge() const { return challenge_; }
    uint32_t seed() const { return seed_; }
    const std::string& seedText() const { return seedText_; }
    bool endlessMode() const { return endlessMode_; }
    SortMode sortMode() const { return sortMode_; }
    int ante() const { return ante_; }
    BlindType blindType() const { return blindType_; }
    int handsLeft() const { return handsLeft_; }
    int discardsLeft() const { return discardsLeft_; }
    int maxHands() const { return maxHands_; }
    int maxDiscards() const { return maxDiscards_; }
    int handSize() const { return handSize_; }
    int64_t roundScore() const { return roundScore_; }
    int money() const { return money_; }
    int lastRoundPayout() const { return lastPayout_; }
    const std::vector<PayoutLine>& lastPayoutLines() const { return lastPayoutLines_; }
    int roundNumber() const { return roundNumber_; }
    bool grosMichelExtinct() const { return grosMichelExtinct_; }
    int tarotsUsedThisRun() const { return tarotsUsedThisRun_; }
    int blindsSkippedThisRun() const { return blindsSkippedThisRun_; }
    int discardsUsedThisRound() const { return discardsUsedThisRound_; }
    uint32_t uniquePlanetsUsedMask() const { return uniquePlanetsUsedMask_; }
    uint16_t handsPlayedThisRoundMask() const { return handsPlayedThisRoundMask_; }
    bool hasLastUsedConsumable() const { return hasLastUsedConsumable_; }
    ConsumableId lastUsedConsumable() const { return lastUsedConsumable_; }
    BossEffect currentAnteBoss() const { return currentAnteBoss_; }
    uint32_t usedBossMask() const { return usedBossMask_; }
    HandType mouthLockedHand() const { return mouthLockedHand_; }
    int disabledJokerIndex() const { return disabledJokerIndex_; }
    int forcedSelectedCardId() const { return forcedSelectedCardId_; }
    bool verdantLeafCleared() const { return verdantLeafCleared_; }
    struct JokerNoticeEvent {
        int jokerIndex = -1;
        std::string text;
        bool isMult = false;
        bool isGold = false;
    };

    std::vector<JokerNoticeEvent> consumeJokerNotices() {
        std::vector<JokerNoticeEvent> out;
        out.swap(pendingJokerNotices_);
        return out;
    }

    const std::vector<int>& playedCardIdsThisAnte() const { return playedCardIdsThisAnte_; }

private:
    void buildStandardDeck();
    void drawUpToHandSize();
    void drawFixedCards(int count);
    bool rollDrawFaceDown(const Card& card);
    void populateShopOffers();
    void populateShopPacks();
    void rollVoucherForCurrentAnte();
    void rollTagsForCurrentAnte();
    void applySkipTag(SkipTagId tag);
    int applyShopDiscount(int basePrice) const;
    int baseRerollCost() const;
    HandType mostPlayedHandType() const;
    Edition rollCardEdition(int extraMult = 1);
    void openBoosterPack(BoosterPackType type, GamePhase returnPhase = GamePhase::Shop);
    void closeBoosterPack();
    void pushConsumable(ConsumableId id, bool negative = false);
    void eraseConsumableAt(int idx);
    void syncConsumableNegativeSize();
    bool isCardPermanentlyDebuffed(const Card& c) const;
    void refreshCardDebuff(Card& c) const;
    void adjustDisabledJokerOnErase(int erasedIdx);
    void rollBossForCurrentAnte();
    void disableCurrentBossBlind(const char* reason);
    void refreshCeruleanBellSelection();
    void rollCrimsonHeartDisabledJoker();
    bool isCardPlayedThisAnte(int cardId) const;
    void triggerPerkeoOnLeaveShop();
    bool isJokerActiveAt(int idx) const;
    int resolveEffectiveJokerIndex(int idx, int depth = 0) const;
    bool ownsJoker(JokerId id) const;
    bool ownsJokerAny(JokerId id) const;
    int countOwnedJokers(JokerId id) const;
    int countEffectiveJokers(JokerId id) const;
    void emitJokerNotice(int idx, const std::string& text, bool isMult = false, bool isGold = false);
    bool isPlanetUnlocked(ConsumableId id) const;
    ConsumableId rollRandomPlanet();
    ConsumableId rollRandomTarot();
    ConsumableId rollRandomSpectral(bool includeRare = false);
    JokerId rollWeightedShopJoker(const std::vector<JokerId>& exclude);
    JokerScoringContext buildJokerScoringContext(HandType playedType,
                                                 bool isPreview,
                                                 const std::vector<Card>* heldCards) const;
    void applyPreScoringJokerScaling(const HandEvaluation& eval);
    void applyPostScoringJokerUpdates(HandType playedType);
    void applyEndOfRoundJokerUpdates();
    void notifyPlanetUsed(ConsumableId planetId);
    void notifyCardSold(int excludeJokerIdx = -1);

    std::mt19937 rng_;
    std::vector<Card> fullDeck_;
    std::vector<Card> drawPile_;
    std::vector<Card> hand_;
    std::vector<Card> discardPile_;
    std::vector<Card> lastPlayed_;

    std::vector<JokerInstance> jokers_;
    std::vector<ConsumableId> consumables_;
    std::vector<uint8_t> consumableNegative_;
    std::vector<ShopOffer> shopOffers_;

    HandLevelTable handLevels_;
    ScoreBreakdown lastBreakdown_;
    BlindInfo blindInfo_;
    std::string lastMessage_;

    GamePhase phase_ = GamePhase::MainMenu;
    DeckType deckType_ = DeckType::Red;
    SortMode sortMode_ = SortMode::ByRank;

    int ante_ = 1;
    BlindType blindType_ = BlindType::Small;
    int roundNumber_ = 1;
    int maxHands_ = 4;
    int maxDiscards_ = 3;
    int handSize_ = 8;
    int handsLeft_ = 4;
    int discardsLeft_ = 3;
    int64_t roundScore_ = 0;
    int money_ = 4;
    int lastPayout_ = 0;
    std::vector<PayoutLine> lastPayoutLines_;
    int rerollCost_ = 5;
    int freeRerollsLeft_ = 0;
    int handsPlayedThisRoundCount_ = 0;
    int nextCardId_ = 53;

    bool grosMichelExtinct_ = false;
    int tarotsUsedThisRun_ = 0;
    int blindsSkippedThisRun_ = 0;
    int discardsUsedThisRound_ = 0;
    uint32_t uniquePlanetsUsedMask_ = 0;
    uint16_t handsPlayedThisRoundMask_ = 0;
    bool hasLastUsedConsumable_ = false;
    ConsumableId lastUsedConsumable_ = ConsumableId::Pluto;

    BossEffect currentAnteBoss_ = BossEffect::TheHook;
    uint32_t usedBossMask_ = 0;
    HandType mouthLockedHand_ = HandType::None;
    int disabledJokerIndex_ = -1;
    int forcedSelectedCardId_ = -1;
    bool verdantLeafCleared_ = false;
    std::vector<int> playedCardIdsThisAnte_;

    uint32_t ownedVouchersMask_ = 0;
    bool hasShopVoucher_ = true;
    VoucherId shopVoucherId_ = VoucherId::Overstock;
    bool shopVoucherSold_ = false;
    std::vector<BoosterPackOffer> shopPacks_;
    BoosterPackType activePackType_ = BoosterPackType::Arcana;
    int packPicksRemaining_ = 0;
    std::vector<PackChoice> packChoices_;
    GamePhase packReturnPhase_ = GamePhase::Shop;
    std::vector<std::pair<BoosterPackType, GamePhase>> pendingPackQueue_;
    bool lastPickUsedConsumable_ = false;

    SkipTagId smallBlindTag_ = SkipTagId::Investment;
    SkipTagId bigBlindTag_ = SkipTagId::Charm;
    std::vector<SkipTagId> pendingTags_;
    int roundBonusHandSize_ = 0;

    StakeId stake_ = StakeId::White;
    ChallengeId challenge_ = ChallengeId::None;
    int inflationExtraCost_ = 0;
    bool bossDisabledByLuchador_ = false;
    bool isSeeded_ = false;
    uint8_t skippedBlindsMask_ = 0;
    uint32_t seed_ = 0;
    std::string seedText_ = "BALATRO1";
    bool endlessMode_ = false;
    std::vector<JokerNoticeEvent> pendingJokerNotices_;
};

} // namespace balatro
