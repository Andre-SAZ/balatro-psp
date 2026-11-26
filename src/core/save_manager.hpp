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
    std::array<uint8_t, static_cast<std::size_t>(JokerId::Count)> discoveredJokers{};
    std::array<uint8_t, static_cast<std::size_t>(ConsumableId::Count)> discoveredConsumables{};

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
    explicit SaveManager(std::string saveDir = "save");

    // Profile (Roguelite permanent meta-progression)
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
    std::string profilePath() const { return saveDir_ + "/profile.sav"; }
    std::string runPath() const { return saveDir_ + "/run.sav"; }

    std::string saveDir_;
};

} // namespace balatro
