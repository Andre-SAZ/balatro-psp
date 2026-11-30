#pragma once

#include "game_state.hpp"
#include "save_manager.hpp"

#include <cstddef>
#include <cstdint>

namespace balatro {

// Fixed-layout static RAM mirror for RetroAchievements (rcheevos / PPSSPP).
// Search PSP RAM for the 4-byte ASCII signature "BLRA" (0x41524C42) to locate
// this 208-byte block, or read its static ELF symbol `g_balatroRAState`.
struct alignas(16) RAState {
    uint32_t magic;                          // +0x00: 0x41524C42 ("BLRA")
    uint32_t version;                        // +0x04: 2
    uint32_t frameCounter;                   // +0x08: increments every frame
    uint8_t phase;                           // +0x0C: GamePhase enum (7 = BoosterPack, 8 = Victory, 9 = GameOver)
    uint8_t inRun;                           // +0x0D: 1 if inside an active run, 0 in lobby
    uint8_t isSeeded;                        // +0x0E: 1 if run uses a custom user-entered seed
    uint8_t endlessMode;                     // +0x0F: 1 if continuing past Ante 8
    uint8_t deckId;                          // +0x10: DeckType (0..14)
    uint8_t stakeId;                         // +0x11: StakeId (0..7)
    uint8_t challengeId;                     // +0x12: ChallengeId (0 = Standard, 1..20 = Challenges)
    uint8_t blindType;                       // +0x13: 0 = Small, 1 = Big, 2 = Boss
    uint8_t bossEffectId;                    // +0x14: BossEffect enum
    uint8_t handsLeft;                       // +0x15: remaining hands in current blind
    uint8_t discardsLeft;                    // +0x16: remaining discards in current blind
    uint8_t jokerCount;                      // +0x17: currently owned jokers
    uint8_t consumableCount;                 // +0x18: currently held consumables
    uint8_t voucherCount;                    // +0x19: owned vouchers in current run
    uint8_t lastHandType;                    // +0x1A: HandType of last played hand
    uint8_t unlockAllFlag;                   // +0x1B: 1 if Profile "Unlock All" toggle is active
    int32_t ante;                            // +0x1C: current Ante (1..8+)
    int32_t money;                           // +0x20: current money (signed, Credit Card can go negative)
    uint32_t deckSize;                       // +0x24: total cards in full deck
    uint32_t roundScoreLo;                   // +0x28: low 32 bits of current round score
    uint32_t roundScoreHi;                   // +0x2C: high 32 bits of current round score
    uint32_t blindTargetLo;                  // +0x30: low 32 bits of blind target score
    uint32_t blindTargetHi;                  // +0x34: high 32 bits of blind target score
    uint32_t lastHandScoreLo;                // +0x38: low 32 bits of last played hand score
    uint32_t lastHandScoreHi;                // +0x3C: high 32 bits of last played hand score
    int32_t lastHandChips;                   // +0x40: chips of last played hand
    int32_t lastHandMult;                    // +0x44: mult of last played hand
    uint32_t ownedVouchersMask;              // +0x48: bitmask of owned VoucherId
    uint32_t profileTotalRuns;               // +0x4C: total runs started
    uint32_t profileTotalWins;               // +0x50: total Ante 8 wins
    uint32_t profileTotalHandsPlayed;        // +0x54: total hands played
    uint32_t profileBestAnte;                // +0x58: highest Ante reached
    uint32_t profileBestHandScoreLo;         // +0x5C: low 32 bits of best single hand score
    uint32_t profileBestHandScoreHi;         // +0x60: high 32 bits of best single hand score
    uint32_t profileCompletedChallengesMask; // +0x64: bit (challengeId - 1) set for each beaten challenge (20 bits)
    uint16_t profileDiscoveredJokers;        // +0x68: count of discovered Jokers (0..150)
    uint16_t profileDiscoveredConsumables;   // +0x6A: count of discovered Consumables (0..52)
    uint8_t profileDeckMaxStake[15];         // +0x6C: max stake per deck (0..7 unlocked, 8 = Gold beaten)
    uint8_t victoryCountThisSession;         // +0x7B: increments each time Ante 8 Boss is defeated
    // --- Added in v2 (v1.0.1) ---
    uint8_t ownedJokerIds[20];               // +0x7C: 0 = empty, 1..150 = static_cast<uint8_t>(JokerId) + 1
    uint8_t ownedJokerEditions[20];          // +0x90: 0 = Base, 1 = Foil, 2 = Holo, 3 = Polychrome, 4 = Negative
    uint8_t playedHandCount;                 // +0xA4: number of cards in last played hand (0..5)
    uint8_t playedCardRank[5];               // +0xA5: 0 = empty, 1 = 2 .. 9 = 10, 10 = J, 11 = Q, 12 = K, 13 = A
    uint8_t playedCardSuit[5];               // +0xAA: 0 = Hearts, 1 = Clubs, 2 = Diamonds, 3 = Spades
    uint8_t playedCardEnhancement[5];        // +0xAF: 0 = None, 1 = Bonus, 2 = Mult, 3 = Wild, 4 = Glass, 5 = Steel, 6 = Stone, 7 = Gold, 8 = Lucky
    uint8_t playedCardEdition[5];            // +0xB4: 0 = Base, 1 = Foil, 2 = Holo, 3 = Polychrome, 4 = Negative
    uint8_t playedCardSeal[5];               // +0xB9: 0 = None, 1 = Gold, 2 = Red, 3 = Blue, 4 = Purple
    uint8_t ownedConsumableIds[6];           // +0xBE: 0 = empty, 1..52 = static_cast<uint8_t>(ConsumableId) + 1
    uint8_t reserved[8];                     // +0xC4: reserved (0)
    uint32_t endMagic;                       // +0xCC: 0x444E4542 ("BEND")
};

static_assert(sizeof(RAState) == 208, "RAState must remain a fixed 208-byte block");
static_assert(offsetof(RAState, magic) == 0x00, "magic offset");
static_assert(offsetof(RAState, phase) == 0x0C, "phase offset");
static_assert(offsetof(RAState, ante) == 0x1C, "ante offset");
static_assert(offsetof(RAState, roundScoreLo) == 0x28, "roundScoreLo offset");
static_assert(offsetof(RAState, profileTotalWins) == 0x50, "profileTotalWins offset");
static_assert(offsetof(RAState, profileCompletedChallengesMask) == 0x64, "challengesMask offset");
static_assert(offsetof(RAState, profileDeckMaxStake) == 0x6C, "deckMaxStake offset");
static_assert(offsetof(RAState, ownedJokerIds) == 0x7C, "ownedJokerIds offset");
static_assert(offsetof(RAState, ownedJokerEditions) == 0x90, "ownedJokerEditions offset");
static_assert(offsetof(RAState, playedHandCount) == 0xA4, "playedHandCount offset");
static_assert(offsetof(RAState, playedCardRank) == 0xA5, "playedCardRank offset");
static_assert(offsetof(RAState, playedCardSuit) == 0xAA, "playedCardSuit offset");
static_assert(offsetof(RAState, playedCardEnhancement) == 0xAF, "playedCardEnhancement offset");
static_assert(offsetof(RAState, playedCardEdition) == 0xB4, "playedCardEdition offset");
static_assert(offsetof(RAState, playedCardSeal) == 0xB9, "playedCardSeal offset");
static_assert(offsetof(RAState, ownedConsumableIds) == 0xBE, "ownedConsumableIds offset");
static_assert(offsetof(RAState, endMagic) == 0xCC, "endMagic offset");

inline void syncRAState(volatile RAState& ra, const GameState& game, const ProfileData& profile,
                        bool isSeeded, uint8_t sessionWins, uint32_t frame) {
    ra.magic = 0x41524C42u; // "BLRA"
    ra.version = 2u;
    ra.frameCounter = frame;

    const GamePhase ph = game.phase();
    ra.phase = static_cast<uint8_t>(ph);
    const bool activeRun = (ph == GamePhase::BlindSelect || ph == GamePhase::Playing ||
                            ph == GamePhase::RoundWon || ph == GamePhase::Shop ||
                            ph == GamePhase::BoosterPack || ph == GamePhase::Victory ||
                            ph == GamePhase::GameOver);
    ra.inRun = activeRun ? 1u : 0u;
    ra.isSeeded = isSeeded ? 1u : 0u;
    ra.endlessMode = game.endlessMode() ? 1u : 0u;
    ra.deckId = static_cast<uint8_t>(game.deckType());
    ra.stakeId = static_cast<uint8_t>(game.stake());
    ra.challengeId = static_cast<uint8_t>(game.challenge());
    ra.blindType = static_cast<uint8_t>(game.blindType());
    ra.bossEffectId = static_cast<uint8_t>(game.blindInfo().bossEffect);
    ra.handsLeft = static_cast<uint8_t>(game.handsLeft() > 0 ? game.handsLeft() : 0);
    ra.discardsLeft = static_cast<uint8_t>(game.discardsLeft() > 0 ? game.discardsLeft() : 0);
    ra.jokerCount = static_cast<uint8_t>(game.jokers().size());
    ra.consumableCount = static_cast<uint8_t>(game.consumables().size());
    ra.voucherCount = static_cast<uint8_t>(game.ownedVoucherCount());
    ra.lastHandType = static_cast<uint8_t>(game.lastScoreBreakdown().eval.type);
    ra.unlockAllFlag = profile.areAchievementsDisabled() ? 1u : 0u;
    ra.ante = game.ante();
    ra.money = game.money();
    ra.deckSize = static_cast<uint32_t>(game.fullDeck().size());

    const uint64_t rScore = game.roundScore() > 0 ? static_cast<uint64_t>(game.roundScore()) : 0ull;
    const uint64_t bTarget = game.blindInfo().targetScore > 0 ? static_cast<uint64_t>(game.blindInfo().targetScore) : 0ull;
    const uint64_t lScore = game.lastScoreBreakdown().totalScore > 0 ? static_cast<uint64_t>(game.lastScoreBreakdown().totalScore) : 0ull;
    const uint64_t bestHand = profile.bestHandScore > 0 ? static_cast<uint64_t>(profile.bestHandScore) : 0ull;

    ra.roundScoreLo = static_cast<uint32_t>(rScore & 0xFFFFFFFFull);
    ra.roundScoreHi = static_cast<uint32_t>(rScore >> 32);
    ra.blindTargetLo = static_cast<uint32_t>(bTarget & 0xFFFFFFFFull);
    ra.blindTargetHi = static_cast<uint32_t>(bTarget >> 32);
    ra.lastHandScoreLo = static_cast<uint32_t>(lScore & 0xFFFFFFFFull);
    ra.lastHandScoreHi = static_cast<uint32_t>(lScore >> 32);
    ra.lastHandChips = static_cast<int32_t>(game.lastScoreBreakdown().finalChips);
    ra.lastHandMult = static_cast<int32_t>(game.lastScoreBreakdown().finalMult);
    ra.ownedVouchersMask = game.ownedVouchersMask();

    ra.profileTotalRuns = static_cast<uint32_t>(profile.totalRuns > 0 ? profile.totalRuns : 0);
    ra.profileTotalWins = static_cast<uint32_t>(profile.totalWins > 0 ? profile.totalWins : 0);
    ra.profileTotalHandsPlayed = static_cast<uint32_t>(profile.totalHandsPlayed > 0 ? profile.totalHandsPlayed : 0);
    ra.profileBestAnte = static_cast<uint32_t>(profile.bestAnte > 0 ? profile.bestAnte : 1);
    ra.profileBestHandScoreLo = static_cast<uint32_t>(bestHand & 0xFFFFFFFFull);
    ra.profileBestHandScoreHi = static_cast<uint32_t>(bestHand >> 32);
    ra.profileCompletedChallengesMask = profile.completedChallengesMask;
    ra.profileDiscoveredJokers = static_cast<uint16_t>(profile.discoveredJokerCount());
    ra.profileDiscoveredConsumables = static_cast<uint16_t>(profile.discoveredConsumableCount());
    for (std::size_t i = 0; i < 15 && i < profile.deckMaxStake.size(); ++i) {
        ra.profileDeckMaxStake[i] = profile.deckMaxStake[i];
    }
    ra.victoryCountThisSession = sessionWins;

    // Owned Jokers (up to 20 slots; 0 = empty, 1..150 = JokerId + 1)
    const auto& jokers = game.jokers();
    for (std::size_t i = 0; i < 20; ++i) {
        if (i < jokers.size()) {
            ra.ownedJokerIds[i] = static_cast<uint8_t>(static_cast<uint8_t>(jokers[i].id) + 1u);
            ra.ownedJokerEditions[i] = static_cast<uint8_t>(jokers[i].edition);
        } else {
            ra.ownedJokerIds[i] = 0u;
            ra.ownedJokerEditions[i] = 0u;
        }
    }

    // Last played hand (up to 5 cards)
    const auto& played = game.lastPlayedCards();
    const std::size_t pCount = played.size() < 5 ? played.size() : 5;
    ra.playedHandCount = static_cast<uint8_t>(pCount);
    for (std::size_t i = 0; i < 5; ++i) {
        if (i < pCount) {
            ra.playedCardRank[i] = static_cast<uint8_t>(static_cast<uint8_t>(played[i].rank) + 1u);
            ra.playedCardSuit[i] = static_cast<uint8_t>(played[i].suit);
            ra.playedCardEnhancement[i] = static_cast<uint8_t>(played[i].enhancement);
            ra.playedCardEdition[i] = static_cast<uint8_t>(played[i].edition);
            ra.playedCardSeal[i] = static_cast<uint8_t>(played[i].seal);
        } else {
            ra.playedCardRank[i] = 0u;
            ra.playedCardSuit[i] = 0u;
            ra.playedCardEnhancement[i] = 0u;
            ra.playedCardEdition[i] = 0u;
            ra.playedCardSeal[i] = 0u;
        }
    }

    // Held Consumables (up to 6 slots; 0 = empty, 1..52 = ConsumableId + 1)
    const auto& cons = game.consumables();
    for (std::size_t i = 0; i < 6; ++i) {
        ra.ownedConsumableIds[i] = (i < cons.size())
            ? static_cast<uint8_t>(static_cast<uint8_t>(cons[i]) + 1u)
            : 0u;
    }
    for (std::size_t i = 0; i < 8; ++i) {
        ra.reserved[i] = 0u;
    }
    ra.endMagic = 0x444E4542u; // "BEND"
}

} // namespace balatro
