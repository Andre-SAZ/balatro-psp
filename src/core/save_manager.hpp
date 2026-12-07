#pragma once

#include "game_state.hpp"

#include <array>
#include <cstdint>
#include <string>

namespace balatro {

struct ProfileData {
    int32_t totalRuns = 0;
    int32_t totalWins = 0;
    int32_t totalHandsPlayed = 0;
    int32_t bestAnte = 1;
    int64_t bestHandScore = 0;
    std::array<int32_t, static_cast<std::size_t>(DeckType::Count)> deckWins{};
    std::array<uint8_t, static_cast<std::size_t>(DeckType::Count)> deckMaxStake{}; // 0=White unlocked, 1=Red unlocked..7=Gold unlocked, 8=Gold beaten
    std::array<uint8_t, static_cast<std::size_t>(JokerId::Count)> discoveredJokers{};
    std::array<uint8_t, static_cast<std::size_t>(ConsumableId::Count)> discoveredConsumables{};
    bool unlockAll = false;
    bool unlockAllUsed = false; // permanent flag once Unlock All has ever been enabled on this profile
    uint8_t speedLevel = 0;    // 0=1x, 1=2x, 2=4x
    uint8_t musicVolume = 40;  // 0..100
    uint8_t sfxVolume = 70;    // 0..100
    uint32_t completedChallengesMask = 0; // bit (int(ChallengeId) - 1) set when beaten
    bool highContrastCards = false; // High Contrast deck & suit icons (8BitDeck_opt2)
    uint8_t language = 0;           // 0=English, 1=Portugues (BR), 2=Espanol

    bool areAchievementsDisabled() const {
        return unlockAll || unlockAllUsed;
    }

    void setUnlockAll(bool enabled) {
        unlockAll = enabled;
        if (enabled) unlockAllUsed = true;
    }

    int discoveredJokerCount() const {
        int c = 0;
        for (uint8_t v : discoveredJokers) if (v) ++c;
        return c;
    }

    int discoveredConsumableCount() const {
        int c = 0;
        for (uint8_t v : discoveredConsumables) if (v) ++c;
        return c;
    }

    int totalDiscoveredCount() const {
        return discoveredJokerCount() + discoveredConsumableCount();
    }

    int distinctDecksWon() const {
        int c = 0;
        for (int32_t w : deckWins) if (w > 0) ++c;
        return c;
    }

    int highestStakeBeaten() const {
        int hi = 0;
        for (uint8_t s : deckMaxStake) if (s > hi) hi = s;
        return hi;
    }

    bool isDeckUnlocked(DeckType deck) const {
        if (unlockAll) return true;
        switch (deck) {
            case DeckType::Red:       return true;
            case DeckType::Blue:      return totalDiscoveredCount() >= 20;
            case DeckType::Yellow:    return totalDiscoveredCount() >= 50;
            case DeckType::Green:     return totalDiscoveredCount() >= 75;
            case DeckType::Black:     return totalDiscoveredCount() >= 100;
            case DeckType::Magic:     return deckWins[static_cast<std::size_t>(DeckType::Red)] > 0;
            case DeckType::Nebula:    return deckWins[static_cast<std::size_t>(DeckType::Blue)] > 0;
            case DeckType::Ghost:     return deckWins[static_cast<std::size_t>(DeckType::Yellow)] > 0;
            case DeckType::Abandoned: return deckWins[static_cast<std::size_t>(DeckType::Green)] > 0;
            case DeckType::Checkered: return deckWins[static_cast<std::size_t>(DeckType::Black)] > 0;
            case DeckType::Zodiac:    return highestStakeBeaten() >= 2; // Red Stake beaten
            case DeckType::Painted:   return highestStakeBeaten() >= 3; // Green Stake beaten
            case DeckType::Anaglyph:  return highestStakeBeaten() >= 4; // Black Stake beaten
            case DeckType::Plasma:    return highestStakeBeaten() >= 5; // Blue Stake beaten
            case DeckType::Erratic:   return highestStakeBeaten() >= 7; // Orange Stake beaten
            default:                  return false;
        }
    }

    std::string deckUnlockRequirement(DeckType deck) const {
        const int disc = totalDiscoveredCount();
        switch (deck) {
            case DeckType::Blue:      return "Discover 20 items (" + std::to_string(disc) + "/20)";
            case DeckType::Yellow:    return "Discover 50 items (" + std::to_string(disc) + "/50)";
            case DeckType::Green:     return "Discover 75 items (" + std::to_string(disc) + "/75)";
            case DeckType::Black:     return "Discover 100 items (" + std::to_string(disc) + "/100)";
            case DeckType::Magic:     return "Win a run with Red Deck";
            case DeckType::Nebula:    return "Win a run with Blue Deck";
            case DeckType::Ghost:     return "Win a run with Yellow Deck";
            case DeckType::Abandoned: return "Win a run with Green Deck";
            case DeckType::Checkered: return "Win a run with Black Deck";
            case DeckType::Zodiac:    return "Win a run on Red Stake or higher";
            case DeckType::Painted:   return "Win a run on Green Stake or higher";
            case DeckType::Anaglyph:  return "Win a run on Black Stake or higher";
            case DeckType::Plasma:    return "Win a run on Blue Stake or higher";
            case DeckType::Erratic:   return "Win a run on Orange Stake or higher";
            default:                  return "Unlocked";
        }
    }

    bool isStakeUnlocked(DeckType deck, StakeId stake) const {
        if (unlockAll) return true;
        const std::size_t d = static_cast<std::size_t>(deck);
        if (d >= deckMaxStake.size()) return false;
        return static_cast<int>(stake) <= static_cast<int>(deckMaxStake[d]);
    }

    bool areChallengesUnlocked() const {
        return unlockAll || distinctDecksWon() >= 5;
    }

    bool isChallengeCompleted(ChallengeId challenge) const {
        const int idx = static_cast<int>(challenge) - 1;
        if (idx < 0 || idx >= 31) return false;
        return (completedChallengesMask & (1u << idx)) != 0;
    }

    int completedChallengeCount() const {
        int c = 0;
        for (int i = 0; i < static_cast<int>(ChallengeId::Count) - 1; ++i) {
            if (completedChallengesMask & (1u << i)) ++c;
        }
        return c;
    }

    void recordWin(DeckType deck, StakeId stake, ChallengeId challenge = ChallengeId::None) {
        ++totalWins;
        if (challenge != ChallengeId::None) {
            const int cidx = static_cast<int>(challenge) - 1;
            if (cidx >= 0 && cidx < 31) {
                completedChallengesMask |= (1u << cidx);
            }
            return; // Challenge runs do not count toward standard Deck wins / Stake unlocks
        }
        const std::size_t d = static_cast<std::size_t>(deck);
        if (d < deckWins.size()) {
            ++deckWins[d];
            const uint8_t nextUnlocked = static_cast<uint8_t>(std::min(8, static_cast<int>(stake) + 1));
            if (nextUnlocked > deckMaxStake[d]) {
                deckMaxStake[d] = nextUnlocked;
            }
        }
    }

    void markJokerDiscovered(JokerId id) {
        const std::size_t idx = static_cast<std::size_t>(id);
        if (idx < discoveredJokers.size()) discoveredJokers[idx] = 1;
    }

    void markConsumableDiscovered(ConsumableId id) {
        const std::size_t idx = static_cast<std::size_t>(id);
        if (idx < discoveredConsumables.size()) discoveredConsumables[idx] = 1;
    }
};

struct RunSavePreview {
    bool valid = false;
    DeckType deckType = DeckType::Red;
    int ante = 1;
    int roundNumber = 1;
    int money = 0;
    GamePhase phase = GamePhase::BlindSelect;
};

class SaveManager {
public:
    static constexpr int kSlotCount = 3;

    explicit SaveManager(std::string saveDir = "save");

    // Active profile slot (0 = P1, 1 = P2, 2 = P3)
    int activeSlot() const { return activeSlot_; }
    void setActiveSlot(int slot);
    int loadActiveSlot();

    // Per-slot queries & management
    bool hasProfileInSlot(int slot) const;
    bool loadProfileInSlot(int slot, ProfileData& outProfile) const;
    RunSavePreview peekRunSaveInSlot(int slot) const;
    void deleteSlot(int slot) const;

    // In-memory (de)serialization used by the native PSP Saved Data Utility
    static std::string encodeProfile(const ProfileData& profile);
    static bool decodeProfile(const std::string& bytes, ProfileData& outProfile);
    static std::string encodeRun(const GameState& game); // empty when not in an active run
    static bool decodeRun(const std::string& bytes, GameState& outGame);
    static std::string encodeSlot(const ProfileData& profile, const std::string& runBlob);
    static bool decodeSlot(const std::string& bytes, ProfileData& outProfile,
                           GameState& outGame, std::string& outRunBlob, bool& outHasRun);

    // Legacy file-based paths (kept only to import pre-v1.2.1 saves)
    // Profile (Roguelite permanent meta-progression for active slot)
    bool saveProfile(const ProfileData& profile) const;
    bool loadProfile(ProfileData& outProfile) const;

    // Mid-run save (auto-saved during a run, deleted on Game Over)
    bool saveRun(const GameState& game) const;
    bool loadRun(GameState& outGame) const;
    bool hasRunSave() const;
    RunSavePreview peekRunSave() const;
    void deleteRunSave() const;

private:
    void ensureDir() const;
    std::string profilePathForSlot(int slot) const;
    std::string runPathForSlot(int slot) const;
    std::string activeSlotPath() const { return saveDir_ + "/active_slot.sav"; }
    std::string profilePath() const { return profilePathForSlot(activeSlot_); }
    std::string runPath() const { return runPathForSlot(activeSlot_); }

    std::string saveDir_;
    int activeSlot_ = 0;
};

} // namespace balatro
