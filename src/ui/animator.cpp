#include "animator.hpp"
#include "assets.hpp"

#include <algorithm>
#include <cmath>

namespace balatro::ui {

namespace {
float Lerp(float a, float b, float t) {
    return a + (b - a) * t;
}
} // namespace

void UIAnimator::reset() {
    handVisuals_.clear();
    scoringCards_.clear();
    scoringVisuals_.clear();
    handJokerEvents_.clear();
    popups_.clear();
    jokerPops_.fill(0.0f);
    stage_ = ScoringStage::Idle;
    stageTimer_ = 0.0f;
    triggerStep_ = 0;
    activePlayedIdx_ = -1;
    chipsPulse_ = 0.0f;
    multPulse_ = 0.0f;
    totalBannerAlpha_ = 0.0f;
}

void UIAnimator::computeHandTargets(const std::vector<Card>& hand, int cursorIdx, bool allowCursor) {
    const int n = static_cast<int>(hand.size());
    if (n == 0) return;

    const int areaLeft = 128;
    const int areaWidth = 296;
    const int spacing = n > 1 ? std::min(40, (areaWidth - kCardW) / (n - 1)) : 0;
    const int totalW = (n - 1) * spacing + kCardW;
    const int startX = areaLeft + (areaWidth - totalW) / 2;
    const float baseY = 186.0f;
    const float mid = (n - 1) * 0.5f;

    for (int i = 0; i < n; ++i) {
        const Card& c = hand[i];
        CardVisual& v = handVisuals_[c.id];

        const float distFromCenter = (static_cast<float>(i) - mid);
        const float arcOffset = distFromCenter * distFromCenter * 0.55f;

        float tx = static_cast<float>(startX + i * spacing);
        float ty = baseY + arcOffset;

        if (c.selected) {
            ty -= 18.0f;
        }
        if (allowCursor && i == cursorIdx) {
            ty -= 5.0f + std::sin(time_ * 6.0f) * 1.6f;
        }

        if (!v.initialized) {
            v.x = 434.0f;
            v.y = 186.0f;
            v.initialized = true;
        }
        v.targetX = tx;
        v.targetY = ty;
    }
}

void UIAnimator::update(float dt, const std::vector<Card>& hand, int cursorIdx, bool allowCursor, AudioManager* audio) {
    time_ += dt;

    chipsPulse_ = std::max(0.0f, chipsPulse_ - dt * 3.8f);
    multPulse_ = std::max(0.0f, multPulse_ - dt * 3.8f);
    for (float& jp : jokerPops_) {
        jp = std::max(0.0f, jp - dt * 4.2f);
    }

    computeHandTargets(hand, cursorIdx, allowCursor);
    const float smooth = std::min(1.0f, dt * 14.0f);
    for (const Card& c : hand) {
        auto it = handVisuals_.find(c.id);
        if (it != handVisuals_.end()) {
            it->second.x = Lerp(it->second.x, it->second.targetX, smooth);
            it->second.y = Lerp(it->second.y, it->second.targetY, smooth);
            it->second.pop = std::max(0.0f, it->second.pop - dt * 5.0f);
        }
    }

    for (auto it = popups_.begin(); it != popups_.end();) {
        it->life += dt;
        it->y += it->vy * dt;
        it->vy *= 0.94f;
        if (it->life >= it->maxLife) {
            it = popups_.erase(it);
        } else {
            ++it;
        }
    }

    if (stage_ != ScoringStage::Idle) {
        updateScoring(dt, audio);
    }
}

void UIAnimator::startScoring(const std::vector<Card>& playedCards,
                              const ScoreBreakdown& breakdown,
                              int64_t scoreBefore,
                              int64_t scoreAfter) {
    scoringCards_ = playedCards;
    scoringVisuals_.clear();
    scoringVisuals_.resize(playedCards.size());
    breakdown_ = breakdown;

    handJokerEvents_.clear();
    for (const auto& ev : breakdown_.jokerEvents) {
        if (ev.cardIndex < 0) {
            handJokerEvents_.push_back(ev);
        }
    }

    scoreBefore_ = scoreBefore;
    scoreAfter_ = scoreAfter;
    displayedRoundScore_ = scoreBefore;
    displayedChips_ = breakdown.baseChips;
    displayedMult_ = breakdown.baseMult;

    stage_ = ScoringStage::SlideIn;
    stageTimer_ = 0.0f;
    triggerStep_ = 0;
    activePlayedIdx_ = -1;
    totalBannerAlpha_ = 0.0f;
    chipsPulse_ = 0.7f;
    multPulse_ = 0.7f;

    const int n = static_cast<int>(playedCards.size());
    const int spacing = 42;
    const int totalW = (n - 1) * spacing + kCardW;
    const int startX = 300 - totalW / 2;

    for (int i = 0; i < n; ++i) {
        CardVisual& sv = scoringVisuals_[i];
        auto it = handVisuals_.find(playedCards[i].id);
        if (it != handVisuals_.end()) {
            sv.x = it->second.x;
            sv.y = it->second.y;
            handVisuals_.erase(it);
        } else {
            sv.x = static_cast<float>(startX + i * spacing);
            sv.y = 180.0f;
        }
        sv.targetX = static_cast<float>(startX + i * spacing);
        sv.targetY = isScoringCard(i) ? 96.0f : 108.0f;
        sv.pop = 0.0f;
        sv.initialized = true;
    }
}

void UIAnimator::skipScoring() {
    if (stage_ == ScoringStage::Idle) return;
    displayedChips_ = breakdown_.finalChips;
    displayedMult_ = breakdown_.finalMult;
    displayedRoundScore_ = scoreAfter_;
    stage_ = ScoringStage::Idle;
    scoringCards_.clear();
    scoringVisuals_.clear();
    handJokerEvents_.clear();
    popups_.clear();
    jokerPops_.fill(0.0f);
    activePlayedIdx_ = -1;
    totalBannerAlpha_ = 0.0f;
}

bool UIAnimator::isScoringCard(int playedIdx) const {
    const auto& idxs = breakdown_.eval.scoringIndices;
    return std::find(idxs.begin(), idxs.end(), playedIdx) != idxs.end();
}

float UIAnimator::jokerPop(int jokerIdx) const {
    if (jokerIdx < 0 || jokerIdx >= static_cast<int>(jokerPops_.size())) return 0.0f;
    return jokerPops_[jokerIdx];
}

void UIAnimator::spawnPopup(float x, float y, const std::string& text, bool isMult) {
    FloatingPopup p;
    p.x = x;
    p.y = y;
    p.text = text;
    p.isMult = isMult;
    popups_.push_back(std::move(p));
}

void UIAnimator::updateScoring(float dt, AudioManager* audio) {
    stageTimer_ += dt;
    const float smooth = std::min(1.0f, dt * 13.0f);

    for (auto& sv : scoringVisuals_) {
        sv.x = Lerp(sv.x, sv.targetX, smooth);
        sv.y = Lerp(sv.y, sv.targetY, smooth);
        sv.pop = std::max(0.0f, sv.pop - dt * 4.0f);
    }

    if (stage_ == ScoringStage::SlideIn) {
        if (stageTimer_ >= 0.26f) {
            stage_ = ScoringStage::CardTriggers;
            stageTimer_ = 0.28f;
            triggerStep_ = 0;
        }
    } else if (stage_ == ScoringStage::CardTriggers) {
        const auto& scoringIdxs = breakdown_.eval.scoringIndices;
        if (triggerStep_ < static_cast<int>(scoringIdxs.size())) {
            if (stageTimer_ >= 0.28f) {
                stageTimer_ = 0.0f;
                const int idx = scoringIdxs[triggerStep_];
                activePlayedIdx_ = idx;
                const Card& c = scoringCards_[idx];
                CardVisual& sv = scoringVisuals_[idx];

                sv.pop = 1.0f;
                if (c.debuffed) {
                    if (audio) audio->play(Sfx::Cancel);
                    spawnPopup(sv.targetX + kCardW * 0.5f, sv.targetY - 6.0f, "DEBUFF", true);
                    ++triggerStep_;
                    return;
                }

                int cardChips = c.baseChips() + c.bonusChips;
                if (c.enhancement == Enhancement::Bonus) cardChips += 30;
                if (c.edition == Edition::Foil) cardChips += 50;

                displayedChips_ += cardChips;
                chipsPulse_ = 1.0f;
                if (audio) audio->play(Sfx::Chips);
                spawnPopup(sv.targetX + kCardW * 0.5f, sv.targetY - 6.0f,
                           "+" + std::to_string(cardChips), false);

                if (c.enhancement == Enhancement::Mult) {
                    displayedMult_ += 4;
                    multPulse_ = 1.0f;
                    if (audio) audio->play(Sfx::MultHit);
                    spawnPopup(sv.targetX + kCardW * 0.5f, sv.targetY - 18.0f, "+4", true);
                } else if (c.enhancement == Enhancement::Glass) {
                    displayedMult_ *= 2;
                    multPulse_ = 1.0f;
                    if (audio) audio->play(Sfx::MultHit);
                    spawnPopup(sv.targetX + kCardW * 0.5f, sv.targetY - 18.0f, "X2", true);
                }

                for (const auto& ev : breakdown_.jokerEvents) {
                    if (ev.cardIndex == idx) {
                        if (ev.jokerIndex >= 0 && ev.jokerIndex < 5) {
                            jokerPops_[ev.jokerIndex] = 1.0f;
                            const float jx = 136.0f + ev.jokerIndex * 44.0f + kCardW * 0.5f;
                            spawnPopup(jx, 64.0f, ev.label, ev.multDelta != 0 || ev.multNum != 1);
                        }
                        displayedChips_ += ev.chipsDelta;
                        displayedMult_ += ev.multDelta;
                        if (ev.chipsDelta != 0) chipsPulse_ = 1.0f;
                        if (ev.multDelta != 0) {
                            multPulse_ = 1.0f;
                            if (audio) audio->play(Sfx::MultHit);
                        }
                    }
                }

                ++triggerStep_;
            }
        } else if (stageTimer_ >= 0.28f) {
            activePlayedIdx_ = -1;
            if (!handJokerEvents_.empty()) {
                stage_ = ScoringStage::JokerTriggers;
                stageTimer_ = 0.28f;
                triggerStep_ = 0;
            } else {
                displayedChips_ = breakdown_.finalChips;
                displayedMult_ = breakdown_.finalMult;
                stage_ = ScoringStage::Tally;
                stageTimer_ = 0.0f;
                chipsPulse_ = 1.0f;
                multPulse_ = 1.0f;
                if (audio) audio->play(Sfx::Chips);
            }
        }
    } else if (stage_ == ScoringStage::JokerTriggers) {
        if (triggerStep_ < static_cast<int>(handJokerEvents_.size())) {
            if (stageTimer_ >= 0.30f) {
                stageTimer_ = 0.0f;
                const auto& ev = handJokerEvents_[triggerStep_];
                if (ev.jokerIndex >= 0 && ev.jokerIndex < 5) {
                    jokerPops_[ev.jokerIndex] = 1.0f;
                    const float jx = 136.0f + ev.jokerIndex * 44.0f + kCardW * 0.5f;
                    spawnPopup(jx, 64.0f, ev.label, ev.multDelta != 0 || ev.multNum != 1);
                }
                displayedChips_ += ev.chipsDelta;
                displayedMult_ += ev.multDelta;
                if (ev.multNum != 1) {
                    displayedMult_ = (displayedMult_ * ev.multNum) / ev.multDen;
                }
                if (ev.chipsDelta != 0) {
                    chipsPulse_ = 1.0f;
                    if (audio) audio->play(Sfx::Chips);
                }
                if (ev.multDelta != 0 || ev.multNum != 1) {
                    multPulse_ = 1.0f;
                    if (audio) audio->play(Sfx::MultHit);
                }
                ++triggerStep_;
            }
        } else if (stageTimer_ >= 0.26f) {
            displayedChips_ = breakdown_.finalChips;
            displayedMult_ = breakdown_.finalMult;
            stage_ = ScoringStage::Tally;
            stageTimer_ = 0.0f;
            chipsPulse_ = 1.0f;
            multPulse_ = 1.0f;
            if (audio) audio->play(Sfx::Chips);
        }
    } else if (stage_ == ScoringStage::Tally) {
        const float dur = 0.62f;
        const float t = std::min(1.0f, stageTimer_ / dur);
        const float ease = 1.0f - (1.0f - t) * (1.0f - t);
        displayedRoundScore_ = scoreBefore_ + static_cast<int64_t>((scoreAfter_ - scoreBefore_) * ease);
        totalBannerAlpha_ = std::min(1.0f, stageTimer_ * 5.0f);

        if (stageTimer_ >= dur + 0.22f) {
            displayedRoundScore_ = scoreAfter_;
            stage_ = ScoringStage::SlideOut;
            stageTimer_ = 0.0f;
            for (auto& sv : scoringVisuals_) {
                sv.targetX = 500.0f;
                sv.targetY = 84.0f;
            }
        }
    } else if (stage_ == ScoringStage::SlideOut) {
        totalBannerAlpha_ = std::max(0.0f, 1.0f - stageTimer_ * 4.5f);
        if (stageTimer_ >= 0.22f) {
            stage_ = ScoringStage::Idle;
            scoringCards_.clear();
            scoringVisuals_.clear();
            handJokerEvents_.clear();
            activePlayedIdx_ = -1;
            totalBannerAlpha_ = 0.0f;
        }
    }
}

const CardVisual* UIAnimator::getHandVisual(int cardId) const {
    auto it = handVisuals_.find(cardId);
    if (it == handVisuals_.end()) return nullptr;
    return &it->second;
}

} // namespace balatro::ui
