#include "save_manager.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace balatro {

namespace {

constexpr uint32_t kProfileMagic = 0x504C5442u; // "BTLP"
constexpr uint32_t kRunMagic = 0x524C5442u;     // "BTLR"
constexpr uint32_t kProfileSaveVersion = 10u;
constexpr uint32_t kRunSaveVersion = 10u;

template <typename T>
void writePod(std::ostream& out, const T& val) {
    out.write(reinterpret_cast<const char*>(&val), sizeof(T));
}

template <typename T>
bool readPod(std::istream& in, T& val) {
    return static_cast<bool>(in.read(reinterpret_cast<char*>(&val), sizeof(T)));
}

void writeCards(std::ostream& out, const std::vector<Card>& cards) {
    const uint32_t n = static_cast<uint32_t>(cards.size());
    writePod(out, n);
    for (const Card& c : cards) {
        writePod(out, static_cast<int32_t>(c.id));
        writePod(out, static_cast<uint8_t>(c.suit));
        writePod(out, static_cast<uint8_t>(c.rank));
        writePod(out, static_cast<uint8_t>(c.enhancement));
        writePod(out, static_cast<uint8_t>(c.edition));
        writePod(out, static_cast<uint8_t>(c.seal));
        writePod(out, static_cast<int32_t>(c.bonusChips));
        writePod(out, static_cast<uint8_t>(c.selected ? 1 : 0));
        writePod(out, static_cast<uint8_t>((c.debuffed ? 1 : 0) | (c.faceDown ? 2 : 0)));
    }
}

bool readCards(std::istream& in, std::vector<Card>& cards, uint32_t version) {
    uint32_t n = 0;
    if (!readPod(in, n) || n > 512) return false;
    cards.clear();
    cards.reserve(n);
    for (uint32_t i = 0; i < n; ++i) {
        Card c{};
        int32_t id = 0, bonus = 0;
        uint8_t suit = 0, rank = 0, enh = 0, ed = 0, seal = 0, sel = 0, deb = 0;
        if (!readPod(in, id) || !readPod(in, suit) || !readPod(in, rank) ||
            !readPod(in, enh) || !readPod(in, ed)) {
            return false;
        }
        if (version >= 4u) {
            if (!readPod(in, seal)) return false;
        }
        if (!readPod(in, bonus) || !readPod(in, sel) || !readPod(in, deb)) {
            return false;
        }
        c.id = id;
        c.suit = static_cast<Suit>(suit < 4 ? suit : 0);
        c.rank = static_cast<Rank>(rank < 13 ? rank : 0);
        c.enhancement = static_cast<Enhancement>(enh);
        c.edition = static_cast<Edition>(ed <= static_cast<uint8_t>(Edition::Negative) ? ed : 0);
        c.seal = static_cast<Seal>(seal <= static_cast<uint8_t>(Seal::Purple) ? seal : 0);
        c.bonusChips = bonus;
        c.selected = (sel != 0);
        c.debuffed = ((deb & 1u) != 0);
        c.faceDown = ((deb & 2u) != 0);
        cards.push_back(c);
    }
    return true;
}

} // namespace

SaveManager::SaveManager(std::string saveDir) : saveDir_(std::move(saveDir)) {}

void SaveManager::ensureDir() const {
    mkdir(saveDir_.c_str(), 0777);
}

std::string SaveManager::profilePathForSlot(int slot) const {
    const int s = (slot >= 0 && slot < kSlotCount) ? slot : 0;
    if (s == 0) return saveDir_ + "/profile.sav";
    return saveDir_ + "/profile_" + std::to_string(s + 1) + ".sav";
}

std::string SaveManager::runPathForSlot(int slot) const {
    const int s = (slot >= 0 && slot < kSlotCount) ? slot : 0;
    if (s == 0) return saveDir_ + "/run.sav";
    return saveDir_ + "/run_" + std::to_string(s + 1) + ".sav";
}

void SaveManager::setActiveSlot(int slot) {
    activeSlot_ = (slot >= 0 && slot < kSlotCount) ? slot : 0;
    ensureDir();
    std::ofstream out(activeSlotPath(), std::ios::binary | std::ios::trunc);
    if (out) {
        const uint8_t s = static_cast<uint8_t>(activeSlot_);
        writePod(out, s);
    }
}

int SaveManager::loadActiveSlot() {
    std::ifstream in(activeSlotPath(), std::ios::binary);
    uint8_t s = 0;
    if (in && readPod(in, s) && s < static_cast<uint8_t>(kSlotCount)) {
        activeSlot_ = static_cast<int>(s);
    } else {
        activeSlot_ = 0;
    }
    return activeSlot_;
}

bool SaveManager::hasProfileInSlot(int slot) const {
    std::ifstream in(profilePathForSlot(slot), std::ios::binary);
    return static_cast<bool>(in);
}

void SaveManager::deleteSlot(int slot) const {
    std::remove(profilePathForSlot(slot).c_str());
    std::remove(runPathForSlot(slot).c_str());
}

static void writeProfileStream(std::ostream& out, const ProfileData& profile) {
    writePod(out, kProfileMagic);
    writePod(out, kProfileSaveVersion);
    writePod(out, profile.totalRuns);
    writePod(out, profile.totalWins);
    writePod(out, profile.totalHandsPlayed);
    writePod(out, profile.bestAnte);
    writePod(out, profile.bestHandScore);
    writePod(out, profile.deckWins);
    writePod(out, profile.discoveredJokers);
    writePod(out, profile.discoveredConsumables);
    writePod(out, profile.deckMaxStake);
    writePod(out, static_cast<uint8_t>(profile.unlockAll ? 1 : 0));
    writePod(out, profile.speedLevel);
    writePod(out, profile.musicVolume);
    writePod(out, profile.sfxVolume);
    writePod(out, profile.completedChallengesMask);
    writePod(out, static_cast<uint8_t>((profile.unlockAll || profile.unlockAllUsed) ? 1 : 0));
    writePod(out, static_cast<uint8_t>(profile.highContrastCards ? 1 : 0));
    writePod(out, profile.language);
}

static bool writeBytesToFile(const std::string& path, const std::string& bytes) {
    const std::string tmp = path + ".tmp";
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.flush();
    const bool ok = static_cast<bool>(out);
    out.close();
    if (!ok) return false;
    std::remove(path.c_str());
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}

std::string SaveManager::encodeProfile(const ProfileData& profile) {
    std::ostringstream os(std::ios::binary);
    writeProfileStream(os, profile);
    return os.str();
}

bool SaveManager::saveProfile(const ProfileData& profile) const {
    ensureDir();
    return writeBytesToFile(profilePath(), encodeProfile(profile));
}


bool SaveManager::loadProfile(ProfileData& outProfile) const {
    return loadProfileInSlot(activeSlot_, outProfile);
}

static bool readProfileStream(std::istream& in, ProfileData& outProfile) {

    uint32_t magic = 0, version = 0;
    if (!readPod(in, magic) || !readPod(in, version)) return false;
    if (magic != kProfileMagic || version < 1u || version > kProfileSaveVersion) return false;

    ProfileData tmp{};
    if (!readPod(in, tmp.totalRuns) ||
        !readPod(in, tmp.totalWins) ||
        !readPod(in, tmp.totalHandsPlayed) ||
        !readPod(in, tmp.bestAnte) ||
        !readPod(in, tmp.bestHandScore)) {
        return false;
    }

    if (version < 3u) {
        std::array<int32_t, 4> legacyDecks{};
        if (!readPod(in, legacyDecks)) return false;
        for (size_t i = 0; i < 4; ++i) tmp.deckWins[i] = legacyDecks[i];
    } else {
        if (!readPod(in, tmp.deckWins)) return false;
    }

    if (!readPod(in, tmp.discoveredJokers)) {
        return false;
    }

    if (version == 1u) {
        std::array<uint8_t, 16> legacy{};
        if (!readPod(in, legacy)) return false;
        for (size_t i = 0; i < 9; ++i) tmp.discoveredConsumables[i] = legacy[i];
        for (size_t i = 0; i < 7; ++i) {
            tmp.discoveredConsumables[static_cast<size_t>(ConsumableId::TheEmpress) + i] = legacy[9 + i];
        }
    } else if (version < 4u) {
        std::array<uint8_t, 34> legacy{};
        if (!readPod(in, legacy)) return false;
        for (size_t i = 0; i < 34; ++i) tmp.discoveredConsumables[i] = legacy[i];
    } else {
        if (!readPod(in, tmp.discoveredConsumables)) return false;
    }

    if (version >= 5u) {
        uint8_t uAll = 0;
        if (!readPod(in, tmp.deckMaxStake) || !readPod(in, uAll)) return false;
        tmp.unlockAll = (uAll != 0);
        tmp.unlockAllUsed = tmp.unlockAll;
    } else {
        // Migrate legacy profile: any deck with wins has at least Red Stake unlocked
        for (size_t i = 0; i < tmp.deckWins.size(); ++i) {
            if (tmp.deckWins[i] > 0) tmp.deckMaxStake[i] = 1;
        }
    }

    if (version >= 6u) {
        uint8_t spd = 0, mus = 40, sfx = 70;
        if (!readPod(in, spd) || !readPod(in, mus) || !readPod(in, sfx)) return false;
        tmp.speedLevel = (spd <= 2) ? spd : 0;
        tmp.musicVolume = (mus <= 100) ? mus : 40;
        tmp.sfxVolume = (sfx <= 100) ? sfx : 70;
    }

    if (version >= 7u) {
        if (!readPod(in, tmp.completedChallengesMask)) return false;
    }

    if (version >= 8u) {
        uint8_t uUsed = 0;
        if (!readPod(in, uUsed)) return false;
        tmp.unlockAllUsed = (uUsed != 0) || tmp.unlockAll;
    }

    if (version >= 9u) {
        uint8_t hc = 0;
        if (!readPod(in, hc)) return false;
        tmp.highContrastCards = (hc != 0);
    }

    if (version >= 10u) {
        uint8_t lang = 0;
        if (!readPod(in, lang)) return false;
        tmp.language = (lang <= 2) ? lang : 0;
    }

    outProfile = tmp;
    return true;
}

bool SaveManager::decodeProfile(const std::string& bytes, ProfileData& outProfile) {
    std::istringstream is(bytes, std::ios::binary);
    return readProfileStream(is, outProfile);
}

bool SaveManager::loadProfileInSlot(int slot, ProfileData& outProfile) const {
    std::ifstream in(profilePathForSlot(slot), std::ios::binary);
    if (!in) return false;
    return readProfileStream(in, outProfile);
}

static bool isSavablePhase(GamePhase ph) {
    return ph == GamePhase::BlindSelect || ph == GamePhase::Playing ||
           ph == GamePhase::RoundWon || ph == GamePhase::Shop ||
           ph == GamePhase::BoosterPack || ph == GamePhase::Victory;
}

static void writeRunStream(std::ostream& out, const GameState& game) {
    const GamePhase ph = game.phase();

    writePod(out, kRunMagic);
    writePod(out, kRunSaveVersion);

    // Header preview fields
    const GamePhase savePhase = (ph == GamePhase::BoosterPack)
                                    ? ((game.packReturnPhase() == GamePhase::BlindSelect) ? GamePhase::BlindSelect : GamePhase::Shop)
                                    : ph;
    writePod(out, static_cast<uint8_t>(savePhase));
    writePod(out, static_cast<uint8_t>(game.deckType()));
    writePod(out, static_cast<int32_t>(game.ante()));
    writePod(out, static_cast<uint8_t>(game.blindType()));
    writePod(out, static_cast<int32_t>(game.roundNumber()));
    writePod(out, static_cast<int32_t>(game.money()));

    // Core run scalars
    writePod(out, static_cast<uint8_t>(game.sortMode()));
    writePod(out, static_cast<int32_t>(game.maxHands()));
    writePod(out, static_cast<int32_t>(game.maxDiscards()));
    writePod(out, static_cast<int32_t>(game.handSize()));
    writePod(out, static_cast<int32_t>(game.handsLeft()));
    writePod(out, static_cast<int32_t>(game.discardsLeft()));
    writePod(out, static_cast<int64_t>(game.roundScore()));
    writePod(out, static_cast<int32_t>(game.lastRoundPayout()));
    writePod(out, static_cast<int32_t>(game.rawRerollCost()));

    // Hand levels
    for (const HandLevel& hl : game.handLevels()) {
        writePod(out, static_cast<int32_t>(hl.level));
        writePod(out, static_cast<int32_t>(hl.timesPlayed));
    }

    // Decks & piles
    writeCards(out, game.fullDeck());
    writeCards(out, game.drawPile());
    writeCards(out, game.hand());
    writeCards(out, game.discardPile());

    // Owned Jokers (exact left-to-right order + per-Joker runtime state + edition)
    const uint32_t jCount = static_cast<uint32_t>(game.jokers().size());
    writePod(out, jCount);
    for (const auto& j : game.jokers()) {
        writePod(out, static_cast<uint16_t>(j.id));
        writePod(out, static_cast<int32_t>(j.bonusChips));
        writePod(out, static_cast<int32_t>(j.bonusMult));
        writePod(out, static_cast<int32_t>(j.xMultHundredths));
        writePod(out, static_cast<int32_t>(j.counter));
        writePod(out, static_cast<int32_t>(j.extraSellValue));
        writePod(out, static_cast<int32_t>(j.targetSuitOrRank));
        writePod(out, static_cast<uint8_t>(j.edition));
    }

    // Owned Consumables
    const uint32_t cCount = static_cast<uint32_t>(game.consumables().size());
    writePod(out, cCount);
    for (const auto cid : game.consumables()) {
        writePod(out, static_cast<uint8_t>(cid));
    }

    // Shop Offers
    const uint32_t sCount = static_cast<uint32_t>(game.shopOffers().size());
    writePod(out, sCount);
    for (const auto& offer : game.shopOffers()) {
        writePod(out, static_cast<uint8_t>(offer.type));
        writePod(out, static_cast<uint16_t>(offer.jokerId));
        writePod(out, static_cast<uint8_t>(offer.consumableId));
        writePod(out, static_cast<int32_t>(offer.price));
        writePod(out, static_cast<uint8_t>(offer.sold ? 1 : 0));
        writePod(out, static_cast<uint8_t>(offer.edition));
    }

    // Run-level tracking for scaling/extinction Jokers & The Fool (v2..v4)
    writePod(out, static_cast<uint8_t>(game.grosMichelExtinct() ? 1 : 0));
    writePod(out, static_cast<int32_t>(game.tarotsUsedThisRun()));
    writePod(out, static_cast<int32_t>(game.blindsSkippedThisRun()));
    writePod(out, static_cast<int32_t>(game.discardsUsedThisRound()));
    writePod(out, static_cast<uint32_t>(game.uniquePlanetsUsedMask()));
    writePod(out, static_cast<uint16_t>(game.handsPlayedThisRoundMask()));
    writePod(out, static_cast<uint8_t>(game.hasLastUsedConsumable() ? 1 : 0));
    writePod(out, static_cast<uint8_t>(game.lastUsedConsumable()));

    // Boss Blind progression & per-round state (v5)
    writePod(out, static_cast<uint8_t>(game.currentAnteBoss()));
    writePod(out, static_cast<uint32_t>(game.usedBossMask()));
    writePod(out, static_cast<uint8_t>(game.mouthLockedHand()));
    writePod(out, static_cast<int32_t>(game.disabledJokerIndex()));
    writePod(out, static_cast<int32_t>(game.forcedSelectedCardId()));
    writePod(out, static_cast<uint8_t>(game.verdantLeafCleared() ? 1 : 0));
    const uint32_t pCount = static_cast<uint32_t>(game.playedCardIdsThisAnte().size());
    writePod(out, pCount);
    for (int cid : game.playedCardIdsThisAnte()) {
        writePod(out, static_cast<int32_t>(cid));
    }

    // Vouchers & Shop Booster Packs (v6)
    writePod(out, static_cast<uint32_t>(game.ownedVouchersMask()));
    writePod(out, static_cast<uint8_t>(game.hasShopVoucher() ? 1 : 0));
    writePod(out, static_cast<uint8_t>(game.shopVoucherId()));
    writePod(out, static_cast<uint8_t>(game.shopVoucherSold() ? 1 : 0));
    const uint32_t pkCount = static_cast<uint32_t>(game.shopPacks().size());
    writePod(out, pkCount);
    for (const auto& pk : game.shopPacks()) {
        writePod(out, static_cast<uint8_t>(pk.type));
        writePod(out, static_cast<int32_t>(pk.price));
        writePod(out, static_cast<uint8_t>(pk.sold ? 1 : 0));
    }

    // Skip Tags (v7)
    writePod(out, static_cast<uint8_t>(game.smallBlindTag()));
    writePod(out, static_cast<uint8_t>(game.bigBlindTag()));
    const uint32_t ptCount = static_cast<uint32_t>(game.pendingTags().size());
    writePod(out, ptCount);
    for (SkipTagId tid : game.pendingTags()) {
        writePod(out, static_cast<uint8_t>(tid));
    }

    // Stakes, Challenges & Joker Stickers (v8)
    writePod(out, static_cast<uint8_t>(game.stake()));
    writePod(out, static_cast<uint8_t>(game.challenge()));
    for (const auto& j : game.jokers()) {
        const uint8_t flags = static_cast<uint8_t>((j.eternal ? 1 : 0) | (j.rental ? 2 : 0));
        writePod(out, flags);
        writePod(out, static_cast<int8_t>(j.perishableRounds));
    }

    // Seeded runs & Endless Mode (v9)
    writePod(out, static_cast<uint32_t>(game.seed()));
    writePod(out, static_cast<uint8_t>(game.endlessMode() ? 1 : 0));
    char seedBuf[8] = {'B','A','L','A','T','R','O','1'};
    const std::string& st = game.seedText();
    for (size_t i = 0; i < 8; ++i) {
        seedBuf[i] = (i < st.size()) ? st[i] : ' ';
    }
    out.write(seedBuf, 8);

    // Extended persistence (v10): shop offer stickers, Negative consumables, run flags & counters
    for (const auto& offer : game.shopOffers()) {
        const uint8_t sflags = static_cast<uint8_t>((offer.eternal ? 1u : 0u) |
                                                    (offer.perishable ? 2u : 0u) |
                                                    (offer.rental ? 4u : 0u));
        writePod(out, sflags);
    }
    for (size_t i = 0; i < game.consumables().size(); ++i) {
        writePod(out, static_cast<uint8_t>(game.isConsumableNegative(static_cast<int>(i)) ? 1u : 0u));
    }
    writePod(out, static_cast<int32_t>(game.inflationExtraCost()));
    writePod(out, static_cast<int32_t>(game.roundBonusHandSize()));
    writePod(out, static_cast<int32_t>(game.handsPlayedThisRoundCount()));
    writePod(out, static_cast<int32_t>(game.freeRerollsLeft()));
    const uint8_t extFlags = static_cast<uint8_t>((game.bossDisabledByLuchador() ? 1u : 0u) |
                                                  (game.isSeeded() ? 2u : 0u));
    writePod(out, extFlags);
    writePod(out, static_cast<uint8_t>(game.packReturnPhase()));
    writePod(out, static_cast<uint8_t>(game.skippedBlindsMask()));

}

std::string SaveManager::encodeRun(const GameState& game) {
    if (!isSavablePhase(game.phase())) return std::string();
    std::ostringstream os(std::ios::binary);
    writeRunStream(os, game);
    return os.str();
}

bool SaveManager::saveRun(const GameState& game) const {
    const std::string bytes = encodeRun(game);
    if (bytes.empty()) return false;
    ensureDir();
    return writeBytesToFile(runPath(), bytes);
}


RunSavePreview SaveManager::peekRunSave() const {
    return peekRunSaveInSlot(activeSlot_);
}

RunSavePreview SaveManager::peekRunSaveInSlot(int slot) const {
    RunSavePreview p{};
    std::ifstream in(runPathForSlot(slot), std::ios::binary);
    if (!in) return p;

    uint32_t magic = 0, version = 0;
    uint8_t ph = 0, deck = 0, btype = 0;
    int32_t ante = 1, round = 1, money = 0;
    if (!readPod(in, magic) || !readPod(in, version)) return p;
    if (magic != kRunMagic || version < 1u || version > kRunSaveVersion) return p;
    if (!readPod(in, ph) || !readPod(in, deck) || !readPod(in, ante) ||
        !readPod(in, btype) || !readPod(in, round) || !readPod(in, money)) {
        return p;
    }

    p.valid = true;
    p.phase = static_cast<GamePhase>(ph);
    p.deckType = static_cast<DeckType>(deck < static_cast<uint8_t>(DeckType::Count) ? deck : 0);
    p.ante = ante;
    p.roundNumber = round;
    p.money = money;
    return p;
}

bool SaveManager::hasRunSave() const {
    return peekRunSave().valid;
}

void SaveManager::deleteRunSave() const {
    std::remove(runPath().c_str());
}

static bool readRunStream(std::istream& in, GameState& outGame) {

    uint32_t magic = 0, version = 0;
    if (!readPod(in, magic) || !readPod(in, version)) return false;
    if (magic != kRunMagic || version < 1u || version > kRunSaveVersion) return false;

    GameState::Snapshot snap{};
    uint8_t ph = 0, deck = 0, btype = 0, sortM = 0;
    int32_t ante = 1, round = 1, money = 0;
    int32_t maxH = 4, maxD = 3, hSize = 8, hLeft = 4, dLeft = 3, payout = 0, reroll = 5;
    int64_t rScore = 0;

    if (!readPod(in, ph) || !readPod(in, deck) || !readPod(in, ante) ||
        !readPod(in, btype) || !readPod(in, round) || !readPod(in, money) ||
        !readPod(in, sortM) || !readPod(in, maxH) || !readPod(in, maxD) ||
        !readPod(in, hSize) || !readPod(in, hLeft) || !readPod(in, dLeft) ||
        !readPod(in, rScore) || !readPod(in, payout) || !readPod(in, reroll)) {
        return false;
    }

    snap.phase = static_cast<GamePhase>(ph);
    snap.deckType = static_cast<DeckType>(deck < static_cast<uint8_t>(DeckType::Count) ? deck : 0);
    snap.ante = ante;
    snap.blindType = static_cast<BlindType>(btype <= 2 ? btype : 0);
    snap.roundNumber = round;
    snap.money = money;
    snap.sortMode = static_cast<SortMode>(sortM <= 1 ? sortM : 0);
    snap.maxHands = maxH;
    snap.maxDiscards = maxD;
    snap.handSize = hSize;
    snap.handsLeft = hLeft;
    snap.discardsLeft = dLeft;
    snap.roundScore = rScore;
    snap.lastPayout = payout;
    snap.rerollCost = reroll;

    snap.handLevels = createDefaultHandLevels();
    for (HandLevel& hl : snap.handLevels) {
        int32_t lvl = 1, played = 0;
        if (!readPod(in, lvl) || !readPod(in, played)) return false;
        hl.level = lvl;
        hl.timesPlayed = played;
    }

    if (!readCards(in, snap.fullDeck, version) ||
        !readCards(in, snap.drawPile, version) ||
        !readCards(in, snap.hand, version) ||
        !readCards(in, snap.discardPile, version)) {
        return false;
    }

    uint32_t jCount = 0;
    if (!readPod(in, jCount) || jCount > 32) return false;
    for (uint32_t i = 0; i < jCount; ++i) {
        uint16_t jid = 0;
        if (!readPod(in, jid) || jid >= static_cast<uint16_t>(JokerId::Count)) return false;
        JokerInstance ji{static_cast<JokerId>(jid)};
        if (version >= 2u) {
            if (!readPod(in, ji.bonusChips) ||
                !readPod(in, ji.bonusMult) ||
                !readPod(in, ji.xMultHundredths) ||
                !readPod(in, ji.counter) ||
                !readPod(in, ji.extraSellValue) ||
                !readPod(in, ji.targetSuitOrRank)) {
                return false;
            }
        }
        if (version >= 3u) {
            uint8_t ed = 0;
            if (!readPod(in, ed)) return false;
            ji.edition = static_cast<Edition>(ed <= static_cast<uint8_t>(Edition::Negative) ? ed : 0);
        }
        snap.jokers.push_back(ji);
    }

    uint32_t cCount = 0;
    if (!readPod(in, cCount) || cCount > 256) return false;
    for (uint32_t i = 0; i < cCount; ++i) {
        uint8_t cid = 0;
        if (!readPod(in, cid) || cid >= static_cast<uint8_t>(ConsumableId::Count)) return false;
        snap.consumables.push_back(static_cast<ConsumableId>(cid));
    }

    uint32_t sCount = 0;
    if (!readPod(in, sCount) || sCount > 16) return false;
    for (uint32_t i = 0; i < sCount; ++i) {
        uint8_t t = 0, cid = 0, sold = 0;
        uint16_t jid = 0;
        int32_t price = 0;
        if (!readPod(in, t) || !readPod(in, jid) || !readPod(in, cid) ||
            !readPod(in, price) || !readPod(in, sold)) {
            return false;
        }
        ShopOffer offer{};
        offer.type = static_cast<ShopOffer::Type>(t <= 1 ? t : 0);
        offer.jokerId = static_cast<JokerId>(jid < static_cast<uint16_t>(JokerId::Count) ? jid : 0);
        offer.consumableId = static_cast<ConsumableId>(cid < static_cast<uint8_t>(ConsumableId::Count) ? cid : 0);
        offer.price = price;
        offer.sold = (sold != 0);
        if (version >= 3u) {
            uint8_t ed = 0;
            if (!readPod(in, ed)) return false;
            offer.edition = static_cast<Edition>(ed <= static_cast<uint8_t>(Edition::Negative) ? ed : 0);
        }
        snap.shopOffers.push_back(offer);
    }

    if (version >= 2u) {
        uint8_t extinct = 0;
        int32_t tarots = 0, skips = 0, discRound = 0;
        uint32_t planetsMask = 0;
        uint16_t handsRoundMask = 0;
        if (!readPod(in, extinct) || !readPod(in, tarots) || !readPod(in, skips) ||
            !readPod(in, discRound) || !readPod(in, planetsMask) || !readPod(in, handsRoundMask)) {
            return false;
        }
        snap.grosMichelExtinct = (extinct != 0);
        snap.tarotsUsedThisRun = tarots;
        snap.blindsSkippedThisRun = skips;
        snap.discardsUsedThisRound = discRound;
        snap.uniquePlanetsUsedMask = planetsMask;
        snap.handsPlayedThisRoundMask = handsRoundMask;
    }

    if (version >= 4u) {
        uint8_t hasLast = 0, lastCid = 0;
        if (!readPod(in, hasLast) || !readPod(in, lastCid)) return false;
        snap.hasLastUsedConsumable = (hasLast != 0);
        snap.lastUsedConsumable = static_cast<ConsumableId>(
            lastCid < static_cast<uint8_t>(ConsumableId::Count) ? lastCid : 0);
    }

    if (version >= 5u) {
        uint8_t curBoss = 0, mouthHand = 0, vLeaf = 0;
        uint32_t bossMask = 0, pCount = 0;
        int32_t disJoker = -1, forcedCard = -1;
        if (!readPod(in, curBoss) || !readPod(in, bossMask) || !readPod(in, mouthHand) ||
            !readPod(in, disJoker) || !readPod(in, forcedCard) || !readPod(in, vLeaf) ||
            !readPod(in, pCount) || pCount > 512) {
            return false;
        }
        snap.currentAnteBoss = static_cast<BossEffect>(
            curBoss < static_cast<uint8_t>(BossEffect::Count) ? curBoss : 1);
        snap.usedBossMask = bossMask;
        snap.mouthLockedHand = static_cast<HandType>(
            mouthHand < static_cast<uint8_t>(HandType::Count) ? mouthHand : 0);
        snap.disabledJokerIndex = disJoker;
        snap.forcedSelectedCardId = forcedCard;
        snap.verdantLeafCleared = (vLeaf != 0);
        snap.playedCardIdsThisAnte.reserve(pCount);
        for (uint32_t i = 0; i < pCount; ++i) {
            int32_t cid = 0;
            if (!readPod(in, cid)) return false;
            snap.playedCardIdsThisAnte.push_back(cid);
        }
    }

    if (version >= 6u) {
        uint32_t vMask = 0, pkCount = 0;
        uint8_t hasV = 0, vid = 0, vSold = 0;
        if (!readPod(in, vMask) || !readPod(in, hasV) || !readPod(in, vid) ||
            !readPod(in, vSold) || !readPod(in, pkCount) || pkCount > 8) {
            return false;
        }
        snap.ownedVouchersMask = vMask;
        snap.hasShopVoucher = (hasV != 0);
        snap.shopVoucherId = static_cast<VoucherId>(vid < static_cast<uint8_t>(VoucherId::Count) ? vid : 0);
        snap.shopVoucherSold = (vSold != 0);
        snap.shopPacks.reserve(pkCount);
        for (uint32_t i = 0; i < pkCount; ++i) {
            uint8_t pt = 0, ps = 0;
            int32_t pp = 4;
            if (!readPod(in, pt) || !readPod(in, pp) || !readPod(in, ps)) return false;
            BoosterPackOffer po{};
            po.type = static_cast<BoosterPackType>(pt < static_cast<uint8_t>(BoosterPackType::Count) ? pt : 0);
            po.price = pp;
            po.sold = (ps != 0);
            snap.shopPacks.push_back(po);
        }
    }

    if (version >= 7u) {
        uint8_t st = 0, bt = 0;
        uint32_t ptCount = 0;
        if (!readPod(in, st) || !readPod(in, bt) || !readPod(in, ptCount) || ptCount > 16) {
            return false;
        }
        snap.smallBlindTag = static_cast<SkipTagId>(st < static_cast<uint8_t>(SkipTagId::Count) ? st : 0);
        snap.bigBlindTag = static_cast<SkipTagId>(bt < static_cast<uint8_t>(SkipTagId::Count) ? bt : 0);
        snap.pendingTags.reserve(ptCount);
        for (uint32_t i = 0; i < ptCount; ++i) {
            uint8_t tid = 0;
            if (!readPod(in, tid)) return false;
            snap.pendingTags.push_back(static_cast<SkipTagId>(tid < static_cast<uint8_t>(SkipTagId::Count) ? tid : 0));
        }
    }

    if (version >= 8u) {
        uint8_t st = 0, ch = 0;
        if (!readPod(in, st) || !readPod(in, ch)) return false;
        snap.stake = static_cast<StakeId>(st < static_cast<uint8_t>(StakeId::Count) ? st : 0);
        snap.challenge = static_cast<ChallengeId>(ch < static_cast<uint8_t>(ChallengeId::Count) ? ch : 0);
        for (auto& j : snap.jokers) {
            uint8_t flags = 0;
            int8_t perish = -1;
            if (!readPod(in, flags) || !readPod(in, perish)) return false;
            j.eternal = (flags & 1u) != 0;
            j.rental = (flags & 2u) != 0;
            j.perishableRounds = perish;
        }
    }

    if (version >= 9u) {
        uint32_t sd = 0;
        uint8_t endM = 0;
        char seedBuf[8] = {};
        if (!readPod(in, sd) || !readPod(in, endM) || !in.read(seedBuf, 8)) return false;
        snap.seed = sd;
        snap.endlessMode = (endM != 0);
        std::string s(seedBuf, 8);
        while (!s.empty() && s.back() == ' ') s.pop_back();
        snap.seedText = s.empty() ? GameState::formatSeedFromUint(sd) : s;
    }

    if (version >= 10u) {
        for (auto& offer : snap.shopOffers) {
            uint8_t sflags = 0;
            if (!readPod(in, sflags)) return false;
            offer.eternal = (sflags & 1u) != 0;
            offer.perishable = (sflags & 2u) != 0;
            offer.rental = (sflags & 4u) != 0;
        }
        snap.consumableNegative.resize(snap.consumables.size(), 0);
        for (size_t i = 0; i < snap.consumables.size(); ++i) {
            uint8_t neg = 0;
            if (!readPod(in, neg)) return false;
            snap.consumableNegative[i] = (neg != 0) ? 1u : 0u;
        }
        int32_t infl = 0, rBonusH = 0, handsPlayedCnt = 0, freeRr = 0;
        uint8_t extFlags = 0, packRet = static_cast<uint8_t>(GamePhase::Shop), skipMask = 0;
        if (!readPod(in, infl) || !readPod(in, rBonusH) || !readPod(in, handsPlayedCnt) ||
            !readPod(in, freeRr) || !readPod(in, extFlags) || !readPod(in, packRet) ||
            !readPod(in, skipMask)) {
            return false;
        }
        snap.inflationExtraCost = infl;
        snap.roundBonusHandSize = rBonusH;
        snap.handsPlayedThisRoundCount = handsPlayedCnt;
        snap.freeRerollsLeft = freeRr;
        snap.bossDisabledByLuchador = (extFlags & 1u) != 0;
        snap.isSeeded = (extFlags & 2u) != 0;
        snap.packReturnPhase = static_cast<GamePhase>(packRet);
        snap.skippedBlindsMask = skipMask;
    }

    outGame.restoreFromSnapshot(snap);
    return true;
}

bool SaveManager::decodeRun(const std::string& bytes, GameState& outGame) {
    std::istringstream is(bytes, std::ios::binary);
    return readRunStream(is, outGame);
}

bool SaveManager::loadRun(GameState& outGame) const {
    std::ifstream in(runPath(), std::ios::binary);
    if (!in) return false;
    return readRunStream(in, outGame);
}

// Manual save slot container: "BSV1" | u32 profileLen | u32 runLen | profile bytes | run bytes
std::string SaveManager::encodeSlot(const ProfileData& profile, const std::string& runBlob) {
    const std::string prof = encodeProfile(profile);
    std::string out = "BSV1";
    auto putU32 = [&out](uint32_t v) {
        out.append(reinterpret_cast<const char*>(&v), sizeof(v));
    };
    putU32(static_cast<uint32_t>(prof.size()));
    putU32(static_cast<uint32_t>(runBlob.size()));
    out += prof;
    out += runBlob;
    return out;
}

bool SaveManager::decodeSlot(const std::string& bytes, ProfileData& outProfile,
                             GameState& outGame, std::string& outRunBlob, bool& outHasRun) {
    outHasRun = false;
    outRunBlob.clear();
    if (bytes.size() < 12 || bytes.compare(0, 4, "BSV1") != 0) return false;
    uint32_t profLen = 0, runLen = 0;
    std::memcpy(&profLen, bytes.data() + 4, 4);
    std::memcpy(&runLen, bytes.data() + 8, 4);
    if (static_cast<uint64_t>(12) + profLen + runLen > bytes.size()) return false;
    ProfileData prof{};
    if (!decodeProfile(bytes.substr(12, profLen), prof)) return false;
    GameState tmp;
    std::string runBytes;
    if (runLen > 0) {
        runBytes = bytes.substr(12 + profLen, runLen);
        if (!decodeRun(runBytes, tmp)) return false;
    }
    outProfile = prof;
    if (runLen > 0) {
        outGame = tmp;
        outRunBlob = runBytes;
        outHasRun = true;
    }
    return true;
}

} // namespace balatro
