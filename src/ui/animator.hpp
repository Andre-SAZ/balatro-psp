#pragma once

#include "../core/card.hpp"
#include "../core/poker_hand.hpp"
#include "audio.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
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
};

enum class ScoringStage : uint8_t {
    Idle = 0,
    SlideIn,
    CardTriggers,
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

    float chipsPulse() const { return chipsPulse_; }
    float multPulse() const { return multPulse_; }
    float totalBannerAlpha() const { return totalBannerAlpha_; }
    float time() const { return time_; }

private:
    void computeHandTargets(const std::vector<Card>& hand, int cursorIdx, bool allowCursor);
    void updateScoring(float dt, AudioManager* audio);
    void spawnPopup(float x, float y, const std::string& text, bool isMult);

    float time_ = 0.0f;
    std::unordered_map<int, CardVisual> handVisuals_;
    std::array<float, 5> jokerPops_{};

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
    int64_t displayedChips_ = 0;
    int64_t displayedMult_ = 0;

    float chipsPulse_ = 0.0f;
    float multPulse_ = 0.0f;
    float totalBannerAlpha_ = 0.0f;

    std::vector<FloatingPopup> popups_;
};

} // namespace balatro::ui
