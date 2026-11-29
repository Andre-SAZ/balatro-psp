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
    discardingCards_.clear();
    discardingVisuals_.clear();
    hiddenDrawIds_.clear();
    dealQueue_.clear();
    deferNewCards_ = false;
    discardTimer_ = 0.0f;
    dealTimer_ = 0.0f;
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

bool UIAnimator::isCardHidden(int cardId) const {
    return hiddenDrawIds_.find(cardId) != hiddenDrawIds_.end();
}

void UIAnimator::releaseDeferredDraws() {
    deferNewCards_ = false;
    if (hiddenDrawIds_.empty()) return;
    dealQueue_.clear();
    for (int id : hiddenDrawIds_) {
        dealQueue_.push_back(id);
    }
    dealTimer_ = 0.0f;
}

void UIAnimator::startDiscard(const std::vector<Card>& discardedCards) {
    discardingCards_ = discardedCards;
    discardingVisuals_.clear();
    discardingVisuals_.reserve(discardedCards.size());
    for (size_t i = 0; i < discardedCards.size(); ++i) {
        const Card& c = discardedCards[i];
        CardVisual v{};
        auto it = handVisuals_.find(c.id);
        if (it != handVisuals_.end()) {
            v = it->second;
            handVisuals_.erase(it);
        } else {
            v.x = 200.0f + static_cast<float>(i) * 32.0f;
            v.y = 186.0f;
            v.initialized = true;
        }
        v.targetX = 520.0f + static_cast<float>(i) * 14.0f;
        v.targetY = 148.0f - static_cast<float>(i) * 6.0f;
        discardingVisuals_.push_back(v);
    }
    discardTimer_ = 0.0f;
    deferNewCards_ = true;
}

void UIAnimator::computeHandTargets(const std::vector<Card>& hand, int cursorIdx, bool allowCursor) {
    const int n = static_cast<int>(hand.size());
    if (n == 0) return;

    // Defer newly drawn cards while scoring or discarding is still playing out
    for (const Card& c : hand) {
        if (handVisuals_.find(c.id) == handVisuals_.end()) {
            if (deferNewCards_) {
                hiddenDrawIds_.insert(c.id);
            }
        }
    }

    const int areaLeft = 128;
    const int areaWidth = 296;
    const int spacing = n > 1 ? std::min(40, (areaWidth - kCardW) / (n - 1)) : 0;
    const int totalW = (n - 1) * spacing + kCardW;
    const int startX = areaLeft + (areaWidth - totalW) / 2;
    const float baseY = 186.0f;
    const float mid = (n - 1) * 0.5f;

    for (int i = 0; i < n; ++i) {
        const Card& c = hand[i];
        if (isCardHidden(c.id)) continue;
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
    const float sdt = dt * speedMultiplier_;

    chipsPulse_ = std::max(0.0f, chipsPulse_ - sdt * 3.8f);
    multPulse_ = std::max(0.0f, multPulse_ - sdt * 3.8f);
    for (float& jp : jokerPops_) {
        jp = std::max(0.0f, jp - sdt * 4.2f);
    }

    computeHandTargets(hand, cursorIdx, allowCursor);
    const float smooth = std::min(1.0f, sdt * 14.0f);
    for (const Card& c : hand) {
        auto it = handVisuals_.find(c.id);
        if (it != handVisuals_.end()) {
            it->second.x = Lerp(it->second.x, it->second.targetX, smooth);
            it->second.y = Lerp(it->second.y, it->second.targetY, smooth);
            it->second.pop = std::max(0.0f, it->second.pop - sdt * 5.0f);
        }
    }

    for (auto it = popups_.begin(); it != popups_.end();) {
        it->life += sdt;
        it->y += it->vy * sdt;
        it->vy *= 0.94f;
        if (it->life >= it->maxLife) {
            it = popups_.erase(it);
        } else {
            ++it;
        }
    }

    if (stage_ != ScoringStage::Idle) {
        updateScoring(sdt, audio);
    }

    // Update Discard fly-off animation
    if (!discardingCards_.empty()) {
        discardTimer_ += sdt;
        const float dSmooth = std::min(1.0f, sdt * 16.0f);
        for (auto& dv : discardingVisuals_) {
            dv.x = Lerp(dv.x, dv.targetX, dSmooth);
            dv.y = Lerp(dv.y, dv.targetY, dSmooth);
        }
        if (discardTimer_ >= 0.24f) {
            discardingCards_.clear();
            discardingVisuals_.clear();
            releaseDeferredDraws();
        }
    }

    // Staggered dealing of newly drawn cards from the Deck pile
    if (!deferNewCards_ && !dealQueue_.empty()) {
        dealTimer_ -= sdt;
        while (!dealQueue_.empty() && dealTimer_ <= 0.0f) {
            const int cid = dealQueue_.front();
            dealQueue_.erase(dealQueue_.begin());
            hiddenDrawIds_.erase(cid);
            CardVisual& v = handVisuals_[cid];
            v.x = 434.0f;
            v.y = 180.0f;
            v.targetX = 434.0f;
            v.targetY = 180.0f;
            v.initialized = true;
            if (audio) audio->play(Sfx::CardSlide);
            dealTimer_ += 0.065f;
        }
    }

    // Update particles
    for (auto it = particles_.begin(); it != particles_.end();) {
        it->life += sdt;
        it->x += it->vx * sdt;
        it->y += it->vy * sdt;
        it->vy += 95.0f * sdt; // light gravity
        if (it->life >= it->maxLife) {
            it = particles_.erase(it);
        } else {
            ++it;
        }
    }

    if (shakeTimer_ > 0.0f) {
        shakeTimer_ = std::max(0.0f, shakeTimer_ - dt);
    }
    if (flashAlpha_ > 0.0f) {
        flashAlpha_ = std::max(0.0f, flashAlpha_ - dt * 3.8f);
    }

    // Update Pack Open animation
    if (packAnimActive_) {
        packAnimTimer_ += sdt;
        if (!packBurstFired_ && packAnimTimer_ >= 0.34f) {
            packBurstFired_ = true;
            flashAlpha_ = 0.85f;
            triggerShake(4.0f, 0.18f);
            spawnBurst(300.0f, 134.0f, 20, 255, 214, 78);
            spawnBurst(300.0f, 134.0f, 12, 186, 120, 255);
            if (audio) audio->play(Sfx::Tarot);
        }
        if (packAnimTimer_ >= 0.90f) {
            packAnimActive_ = false;
        }
    }

    // Update Consumable Use animation
    if (consAnimActive_) {
        consAnimTimer_ += sdt;
        if (consAnimTimer_ >= 0.82f) {
            consAnimActive_ = false;
        }
    }
}

void UIAnimator::startPackOpen(BoosterPackType type) {
    packAnimActive_ = true;
    packBurstFired_ = false;
    packAnimType_ = type;
    packAnimTimer_ = 0.0f;
    triggerShake(2.2f, 0.28f);
}

void UIAnimator::skipPackOpen() {
    packAnimActive_ = false;
    packBurstFired_ = true;
    packAnimTimer_ = 1.0f;
}

float UIAnimator::packCardReveal(int cardIdx) const {
    if (!packAnimActive_) return 1.0f;
    if (packAnimTimer_ < 0.34f) return 0.0f;
    const float localT = packAnimTimer_ - 0.34f - static_cast<float>(cardIdx) * 0.055f;
    if (localT <= 0.0f) return 0.0f;
    const float u = std::min(1.0f, localT / 0.24f);
    // Smooth ease-out cubic
    const float inv = 1.0f - u;
    return 1.0f - inv * inv * inv;
}

void UIAnimator::startConsumableUse(ConsumableId id, const std::string& banner) {
    consAnimActive_ = true;
    consAnimId_ = id;
    consAnimTimer_ = 0.0f;
    consAnimBanner_ = banner;
    flashAlpha_ = 0.45f;
    triggerShake(3.0f, 0.16f);

    const ConsumableDef& d = getConsumableDef(id);
    if (d.kind == ConsumableKind::Planet) {
        spawnBurst(300.0f, 124.0f, 18, 96, 198, 255);
    } else if (d.kind == ConsumableKind::Spectral) {
        spawnBurst(300.0f, 124.0f, 20, 124, 154, 255);
        spawnBurst(300.0f, 124.0f, 10, 255, 224, 102);
    } else {
        spawnBurst(300.0f, 124.0f, 18, 212, 118, 255);
    }
    popAllHandCards();
}

void UIAnimator::triggerShake(float strength, float duration) {
    if (strength >= shakeStrength_ || shakeTimer_ <= 0.0f) {
        shakeStrength_ = strength;
        shakeTimer_ = duration;
    }
}

void UIAnimator::spawnBurst(float x, float y, int count, uint8_t r, uint8_t g, uint8_t b) {
    if (particles_.size() > 64) return;
    for (int i = 0; i < count; ++i) {
        const float angle = (static_cast<float>(i) / static_cast<float>(std::max(1, count))) * 6.28318f +
                            std::sin(time_ * 17.0f + static_cast<float>(i)) * 0.35f;
        const float spd = 48.0f + static_cast<float>((i * 37) % 72);
        SparkParticle p{};
        p.x = x;
        p.y = y;
        p.vx = std::cos(angle) * spd;
        p.vy = std::sin(angle) * spd - 28.0f;
        p.life = 0.0f;
        p.maxLife = 0.36f + static_cast<float>((i * 19) % 24) * 0.01f;
        p.size = (i % 3 == 0) ? 4 : 2;
        p.r = r;
        p.g = g;
        p.b = b;
        particles_.push_back(p);
    }
}

void UIAnimator::notifyMoneyChange(int delta) {
    if (delta == 0) return;
    FloatingPopup p{};
    p.x = 62.0f;
    p.y = 212.0f;
    p.vy = -26.0f;
    p.life = 0.0f;
    p.maxLife = 0.90f;
    p.text = (delta > 0 ? "+$" : "-$") + std::to_string(std::abs(delta));
    p.isMult = (delta < 0);
    p.isGold = (delta > 0);
    popups_.push_back(p);
    if (delta > 0) {
        spawnBurst(62.0f, 218.0f, 8, 255, 214, 72);
    }
}

void UIAnimator::popAllHandCards() {
    for (auto& kv : handVisuals_) {
        kv.second.pop = 1.0f;
    }
}

int UIAnimator::shakeX() const {
    if (shakeTimer_ <= 0.0f) return 0;
    return static_cast<int>(std::sin(time_ * 95.0f) * shakeStrength_);
}

int UIAnimator::shakeY() const {
    if (shakeTimer_ <= 0.0f) return 0;
    return static_cast<int>(std::cos(time_ * 110.0f) * shakeStrength_ * 0.7f);
}

void UIAnimator::startScoring(const std::vector<Card>& playedCards,
                              const ScoreBreakdown& breakdown,
                              int64_t scoreBefore,
                              int64_t scoreAfter) {
    deferNewCards_ = true;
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
    displayedMultF_ = static_cast<double>(breakdown.baseMult);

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
    releaseDeferredDraws();
}

bool UIAnimator::isScoringCard(int playedIdx) const {
    const auto& idxs = breakdown_.eval.scoringIndices;
    return std::find(idxs.begin(), idxs.end(), playedIdx) != idxs.end();
}

float UIAnimator::jokerPop(int jokerIdx) const {
    if (jokerIdx < 0 || jokerIdx >= static_cast<int>(jokerPops_.size())) return 0.0f;
    return jokerPops_[jokerIdx];
}

void UIAnimator::spawnPopup(float x, float y, const std::string& text, bool isMult, bool isGold) {
    FloatingPopup p;
    p.x = x;
    p.y = y;
    p.text = text;
    p.isMult = isMult;
    p.isGold = isGold;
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

                float extraPopupY = sv.targetY - 18.0f;
                if (c.enhancement == Enhancement::Mult) {
                    displayedMultF_ += 4.0;
                    displayedMult_ = std::max<int64_t>(1, static_cast<int64_t>(std::llround(displayedMultF_)));
                    multPulse_ = 1.0f;
                    if (audio) audio->play(Sfx::MultHit);
                    spawnPopup(sv.targetX + kCardW * 0.5f, extraPopupY, "+4", true);
                    extraPopupY -= 12.0f;
                } else if (c.enhancement == Enhancement::Glass) {
                    displayedMultF_ *= 2.0;
                    displayedMult_ = std::max<int64_t>(1, static_cast<int64_t>(std::llround(displayedMultF_)));
                    multPulse_ = 1.0f;
                    if (audio) audio->play(Sfx::MultHit);
                    spawnPopup(sv.targetX + kCardW * 0.5f, extraPopupY, "X2", true);
                    extraPopupY -= 12.0f;
                }

                for (const auto& cp : breakdown_.cardPopups) {
                    if (cp.cardIndex != idx) continue;
                    if (cp.isMult) {
                        if (cp.text == "+20") displayedMultF_ += 20.0;
                        else if (cp.text == "+10") displayedMultF_ += 10.0;
                        else if (cp.text == "X1.5") displayedMultF_ *= 1.5;
                        displayedMult_ = std::max<int64_t>(1, static_cast<int64_t>(std::llround(displayedMultF_)));
                        multPulse_ = 1.0f;
                        if (audio) audio->play(Sfx::MultHit);
                    } else if (cp.isGold) {
                        if (audio) audio->play(Sfx::Coin);
                    }
                    spawnPopup(sv.targetX + kCardW * 0.5f, extraPopupY, cp.text, cp.isMult, cp.isGold);
                    extraPopupY -= 12.0f;
                }

                for (const auto& ev : breakdown_.jokerEvents) {
                    if (ev.cardIndex == idx) {
                        if (ev.jokerIndex >= 0 && ev.jokerIndex < 5) {
                            jokerPops_[ev.jokerIndex] = 1.0f;
                            const float jx = 136.0f + ev.jokerIndex * 44.0f + kCardW * 0.5f;
                            spawnPopup(jx, 64.0f, ev.label, ev.multDelta != 0 || ev.multNum != ev.multDen);
                        }
                        displayedChips_ += ev.chipsDelta;
                        if (ev.multDelta != 0) displayedMultF_ += static_cast<double>(ev.multDelta);
                        if (ev.multNum != ev.multDen && ev.multDen > 0) {
                            displayedMultF_ = std::max(1.0, displayedMultF_ * static_cast<double>(ev.multNum) / static_cast<double>(ev.multDen));
                        }
                        displayedMult_ = std::max<int64_t>(1, static_cast<int64_t>(std::llround(displayedMultF_)));
                        if (ev.chipsDelta != 0) chipsPulse_ = 1.0f;
                        if (ev.multDelta != 0 || ev.multNum != ev.multDen) {
                            multPulse_ = 1.0f;
                            if (audio) audio->play(Sfx::MultHit);
                        }
                    }
                }

                ++triggerStep_;
            }
        } else if (stageTimer_ >= 0.28f) {
            activePlayedIdx_ = -1;
            if (!breakdown_.heldEvents.empty()) {
                stage_ = ScoringStage::HeldTriggers;
                stageTimer_ = 0.28f;
                triggerStep_ = 0;
            } else if (!handJokerEvents_.empty()) {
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
    } else if (stage_ == ScoringStage::HeldTriggers) {
        if (triggerStep_ < static_cast<int>(breakdown_.heldEvents.size())) {
            if (stageTimer_ >= 0.30f) {
                stageTimer_ = 0.0f;
                const auto& ev = breakdown_.heldEvents[triggerStep_];
                float px = 276.0f;
                float py = 176.0f;
                auto it = handVisuals_.find(ev.cardId);
                if (it != handVisuals_.end()) {
                    it->second.pop = 1.0f;
                    px = it->second.x + kCardW * 0.5f;
                    py = it->second.y - 10.0f;
                }
                if (ev.jokerIndex >= 0 && ev.jokerIndex < 5) {
                    jokerPops_[ev.jokerIndex] = 1.0f;
                }
                if (ev.multDelta != 0) {
                    displayedMultF_ += static_cast<double>(ev.multDelta);
                }
                if (ev.multNum != ev.multDen && ev.multDen > 0) {
                    displayedMultF_ = std::max(1.0, displayedMultF_ * static_cast<double>(ev.multNum) / static_cast<double>(ev.multDen));
                }
                displayedMult_ = std::max<int64_t>(1, static_cast<int64_t>(std::llround(displayedMultF_)));
                multPulse_ = 1.0f;
                if (audio) audio->play(Sfx::MultHit);
                spawnPopup(px, py, ev.label, true);
                ++triggerStep_;
            }
        } else if (stageTimer_ >= 0.26f) {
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
                    spawnPopup(jx, 64.0f, ev.label, ev.multDelta != 0 || ev.multNum != ev.multDen);
                }
                displayedChips_ += ev.chipsDelta;
                if (ev.multDelta != 0) {
                    displayedMultF_ += static_cast<double>(ev.multDelta);
                }
                if (ev.multNum != ev.multDen && ev.multDen > 0) {
                    displayedMultF_ = std::max(1.0, displayedMultF_ * static_cast<double>(ev.multNum) / static_cast<double>(ev.multDen));
                }
                displayedMult_ = std::max<int64_t>(1, static_cast<int64_t>(std::llround(displayedMultF_)));
                if (ev.chipsDelta != 0) {
                    chipsPulse_ = 1.0f;
                    if (audio) audio->play(Sfx::Chips);
                }
                if (ev.multDelta != 0 || ev.multNum != ev.multDen) {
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
            releaseDeferredDraws();
        }
    }
}

const CardVisual* UIAnimator::getHandVisual(int cardId) const {
    auto it = handVisuals_.find(cardId);
    if (it == handVisuals_.end()) return nullptr;
    return &it->second;
}

} // namespace balatro::ui
