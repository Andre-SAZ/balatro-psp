#pragma once

#include "../core/card.hpp"
#include "../core/consumable.hpp"
#include "../core/poker_hand.hpp"
#include "audio.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace balatro::ui {

struct CardVisual {
    float x = 0.0f;
    float y = 0.0f;
    float targetX = 0.0f;
    float targetY = 0.0f;
    float pop = 0.0f;
    bool initialized = false;
};

struct FloatingPopup {
    float x = 0.0f;
    float y = 0.0f;
    float vy = -22.0f;
    float life = 0.0f;
    float maxLife = 0.80f;
    std::string text;
    bool isMult = false;
    bool isGold = false;
};

struct SparkParticle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float life = 0.0f;
    float maxLife = 0.45f;
    int size = 3;
    uint8_t r = 255;
    uint8_t g = 215;
    uint8_t b = 72;
};

enum class ScoringStage : uint8_t {
    Idle = 0,
    SlideIn,
    CardTriggers,
    HeldTriggers,
    JokerTriggers,
    Tally,
    SlideOut
};

class UIAnimator {
public:
    void reset();
    void update(float dt, const std::vector<Card>& hand, int cursorIdx, bool allowCursor, AudioManager* audio = nullptr);

    void startScoring(const std::vector<Card>& playedCards,
                      const ScoreBreakdown& breakdown,
                      int64_t scoreBefore,
                      int64_t scoreAfter);
    void skipScoring();

    void startDiscard(const std::vector<Card>& discardedCards);
    bool isDiscarding() const { return !discardingCards_.empty(); }
    bool isCardHidden(int cardId) const;
    const std::vector<Card>& discardingCards() const { return discardingCards_; }
    const std::vector<CardVisual>& discardingVisuals() const { return discardingVisuals_; }

    void startPackOpen(BoosterPackType type);
    void skipPackOpen();
    bool isPackBursting() const { return packAnimActive_ && packAnimTimer_ < 0.34f; }
    bool isPackAnimating() const { return packAnimActive_; }
    BoosterPackType packAnimType() const { return packAnimType_; }
    float packAnimTimer() const { return packAnimTimer_; }
    float packCardReveal(int cardIdx) const;

    void startConsumableUse(ConsumableId id, const std::string& banner);
    bool isConsumableAnimating() const { return consAnimActive_; }
    ConsumableId consAnimId() const { return consAnimId_; }
    float consAnimTimer() const { return consAnimTimer_; }
    const std::string& consAnimBanner() const { return consAnimBanner_; }

    void triggerShake(float strength = 3.0f, float duration = 0.16f);
    void spawnBurst(float x, float y, int count, uint8_t r, uint8_t g, uint8_t b);
    void notifyMoneyChange(int delta);
    void popAllHandCards();
    void setJokerTrayLayout(int jokerCount, int maxSlots);
    void triggerJokerNotice(int jokerIdx, const std::string& text, bool isMult, bool isGold, AudioManager* audio = nullptr);

    int shakeX() const;
    int shakeY() const;
    float flashAlpha() const { return flashAlpha_; }
    const std::vector<SparkParticle>& particles() const { return particles_; }

    bool isScoring() const { return stage_ != ScoringStage::Idle; }
    ScoringStage scoringStage() const { return stage_; }

    const CardVisual* getHandVisual(int cardId) const;
    const std::vector<Card>& scoringCards() const { return scoringCards_; }
    const std::vector<CardVisual>& scoringVisuals() const { return scoringVisuals_; }
    const std::vector<FloatingPopup>& popups() const { return popups_; }

    int activeScoringCardIdx() const { return activePlayedIdx_; }
    bool isScoringCard(int playedIdx) const;
    float jokerPop(int jokerIdx) const;

    const ScoreBreakdown& activeBreakdown() const { return breakdown_; }
    int64_t displayedChips() const { return displayedChips_; }
    int64_t displayedMult() const { return displayedMult_; }
    int64_t displayedRoundScore() const { return displayedRoundScore_; }
    void syncRoundScore(int64_t score) {
        if (!isScoring()) displayedRoundScore_ = score;
    }
    int displayedMoney(int actualMoney) const {
        return (isScoring() && hasDeferredMoney_) ? deferredMoney_ : actualMoney;
    }
    void setDeferredMoney(int moneyBefore) {
        deferredMoney_ = moneyBefore;
        hasDeferredMoney_ = true;
    }
    void clearDeferredMoney() { hasDeferredMoney_ = false; }

    float chipsPulse() const { return chipsPulse_; }
    float multPulse() const { return multPulse_; }
    float totalBannerAlpha() const { return totalBannerAlpha_; }
    float time() const { return time_; }

    void setSpeedMultiplier(float mult) { speedMultiplier_ = mult < 0.5f ? 0.5f : mult; }
    float speedMultiplier() const { return speedMultiplier_; }

private:
    void computeHandTargets(const std::vector<Card>& hand, int cursorIdx, bool allowCursor);
    void updateScoring(float dt, AudioManager* audio);
    void spawnPopup(float x, float y, const std::string& text, bool isMult, bool isGold = false);
    float jokerCenterX(int jokerIdx) const;

    float time_ = 0.0f;
    float speedMultiplier_ = 1.0f;
    std::unordered_map<int, CardVisual> handVisuals_;
    std::array<float, 20> jokerPops_{};
    int jokerTrayCount_ = 0;
    int jokerTrayMaxSlots_ = 5;

    ScoringStage stage_ = ScoringStage::Idle;
    float stageTimer_ = 0.0f;
    int triggerStep_ = 0;
    int activePlayedIdx_ = -1;

    std::vector<Card> scoringCards_;
    std::vector<CardVisual> scoringVisuals_;
    std::vector<JokerTriggerEvent> handJokerEvents_;
    ScoreBreakdown breakdown_{};

    int64_t scoreBefore_ = 0;
    int64_t scoreAfter_ = 0;
    int64_t displayedRoundScore_ = 0;
    int deferredMoney_ = 0;
    bool hasDeferredMoney_ = false;
    int64_t displayedChips_ = 0;
    int64_t displayedMult_ = 0;
    double displayedMultF_ = 0.0;

    float chipsPulse_ = 0.0f;
    float multPulse_ = 0.0f;
    float totalBannerAlpha_ = 0.0f;

    std::vector<FloatingPopup> popups_;
    std::vector<SparkParticle> particles_;

    // Pack opening animation
    bool packAnimActive_ = false;
    bool packBurstFired_ = false;
    BoosterPackType packAnimType_ = BoosterPackType::Arcana;
    float packAnimTimer_ = 0.0f;

    // Consumable use animation (Tarot / Planet / Spectral)
    bool consAnimActive_ = false;
    ConsumableId consAnimId_ = ConsumableId::Pluto;
    float consAnimTimer_ = 0.0f;
    std::string consAnimBanner_;

    // Micro screen shake & flash
    float shakeTimer_ = 0.0f;
    float shakeStrength_ = 0.0f;
    float flashAlpha_ = 0.0f;

    // Discard fly-off & staggered post-scoring/post-discard card dealing
    std::vector<Card> discardingCards_;
    std::vector<CardVisual> discardingVisuals_;
    float discardTimer_ = 0.0f;
    bool deferNewCards_ = false;
    std::unordered_set<int> hiddenDrawIds_;
    std::vector<int> dealQueue_;
    float dealTimer_ = 0.0f;

    void releaseDeferredDraws();
};

} // namespace balatro::ui
