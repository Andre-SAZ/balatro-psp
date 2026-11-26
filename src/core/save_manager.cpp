#include "save_manager.hpp"

#include <cstdio>
#include <fstream>
#include <sys/stat.h>

namespace balatro {

namespace {

constexpr uint32_t kProfileMagic = 0x504C5442u; // "BTLP"
constexpr uint32_t kRunMagic = 0x524C5442u;     // "BTLR"
constexpr uint32_t kSaveVersion = 1u;

template <typename T>
void writePod(std::ofstream& out, const T& val) {
    out.write(reinterpret_cast<const char*>(&val), sizeof(T));
}

template <typename T>
bool readPod(std::ifstream& in, T& val) {
    return static_cast<bool>(in.read(reinterpret_cast<char*>(&val), sizeof(T)));
}

void writeCards(std::ofstream& out, const std::vector<Card>& cards) {
    const uint32_t n = static_cast<uint32_t>(cards.size());
    writePod(out, n);
    for (const Card& c : cards) {
        writePod(out, static_cast<int32_t>(c.id));
        writePod(out, static_cast<uint8_t>(c.suit));
        writePod(out, static_cast<uint8_t>(c.rank));
        writePod(out, static_cast<uint8_t>(c.enhancement));
        writePod(out, static_cast<uint8_t>(c.edition));
        writePod(out, static_cast<int32_t>(c.bonusChips));
        writePod(out, static_cast<uint8_t>(c.selected ? 1 : 0));
        writePod(out, static_cast<uint8_t>(c.debuffed ? 1 : 0));
    }
}

bool readCards(std::ifstream& in, std::vector<Card>& cards) {
    uint32_t n = 0;
    if (!readPod(in, n) || n > 512) return false;
    cards.clear();
    cards.reserve(n);
    for (uint32_t i = 0; i < n; ++i) {
        Card c{};
        int32_t id = 0, bonus = 0;
        uint8_t suit = 0, rank = 0, enh = 0, ed = 0, sel = 0, deb = 0;
        if (!readPod(in, id) || !readPod(in, suit) || !readPod(in, rank) ||
            !readPod(in, enh) || !readPod(in, ed) || !readPod(in, bonus) ||
            !readPod(in, sel) || !readPod(in, deb)) {
            return false;
        }
        c.id = id;
        c.suit = static_cast<Suit>(suit < 4 ? suit : 0);
        c.rank = static_cast<Rank>(rank < 13 ? rank : 0);
        c.enhancement = static_cast<Enhancement>(enh);
        c.edition = static_cast<Edition>(ed);
        c.bonusChips = bonus;
        c.selected = (sel != 0);
        c.debuffed = (deb != 0);
        cards.push_back(c);
    }
    return true;
}

} // namespace

SaveManager::SaveManager(std::string saveDir) : saveDir_(std::move(saveDir)) {}

void SaveManager::ensureDir() const {
    mkdir(saveDir_.c_str(), 0777);
}

bool SaveManager::saveProfile(const ProfileData& profile) const {
    ensureDir();
    const std::string tmp = profilePath() + ".tmp";
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    writePod(out, kProfileMagic);
    writePod(out, kSaveVersion);
    writePod(out, profile.totalRuns);
    writePod(out, profile.totalWins);
    writePod(out, profile.totalHandsPlayed);
    writePod(out, profile.bestAnte);
    writePod(out, profile.bestHandScore);
    writePod(out, profile.deckWins);
    writePod(out, profile.discoveredJokers);
    writePod(out, profile.discoveredConsumables);
    out.flush();
    const bool ok = static_cast<bool>(out);
    out.close();
    if (!ok) return false;

    std::remove(profilePath().c_str());
    return std::rename(tmp.c_str(), profilePath().c_str()) == 0;
}

bool SaveManager::loadProfile(ProfileData& outProfile) const {
    std::ifstream in(profilePath(), std::ios::binary);
    if (!in) return false;

    uint32_t magic = 0, version = 0;
    if (!readPod(in, magic) || !readPod(in, version)) return false;
    if (magic != kProfileMagic || version != kSaveVersion) return false;

    ProfileData tmp{};
    if (!readPod(in, tmp.totalRuns) ||
        !readPod(in, tmp.totalWins) ||
        !readPod(in, tmp.totalHandsPlayed) ||
        !readPod(in, tmp.bestAnte) ||
        !readPod(in, tmp.bestHandScore) ||
        !readPod(in, tmp.deckWins) ||
        !readPod(in, tmp.discoveredJokers) ||
        !readPod(in, tmp.discoveredConsumables)) {
        return false;
    }

    outProfile = tmp;
    return true;
}

bool SaveManager::saveRun(const GameState& game) const {
    // Only save active in-run phases
    const GamePhase ph = game.phase();
    if (ph != GamePhase::BlindSelect && ph != GamePhase::Playing &&
        ph != GamePhase::RoundWon && ph != GamePhase::Shop) {
        return false;
    }

    ensureDir();
    const std::string tmp = runPath() + ".tmp";
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    writePod(out, kRunMagic);
    writePod(out, kSaveVersion);

    // Header preview fields
    writePod(out, static_cast<uint8_t>(ph));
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
    writePod(out, static_cast<int32_t>(game.rerollCost()));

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

    // Owned Jokers (exact left-to-right order)
    const uint32_t jCount = static_cast<uint32_t>(game.jokers().size());
    writePod(out, jCount);
    for (const auto& j : game.jokers()) {
        writePod(out, static_cast<uint16_t>(j.id));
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
    }

    out.flush();
    const bool ok = static_cast<bool>(out);
    out.close();
    if (!ok) return false;

    std::remove(runPath().c_str());
    return std::rename(tmp.c_str(), runPath().c_str()) == 0;
}

RunSavePreview SaveManager::peekRunSave() const {
    RunSavePreview p{};
    std::ifstream in(runPath(), std::ios::binary);
    if (!in) return p;

    uint32_t magic = 0, version = 0;
    uint8_t ph = 0, deck = 0, btype = 0;
    int32_t ante = 1, round = 1, money = 0;
    if (!readPod(in, magic) || !readPod(in, version)) return p;
    if (magic != kRunMagic || version != kSaveVersion) return p;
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

bool SaveManager::loadRun(GameState& outGame) const {
    std::ifstream in(runPath(), std::ios::binary);
    if (!in) return false;

    uint32_t magic = 0, version = 0;
    if (!readPod(in, magic) || !readPod(in, version)) return false;
    if (magic != kRunMagic || version != kSaveVersion) return false;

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

    if (!readCards(in, snap.fullDeck) ||
        !readCards(in, snap.drawPile) ||
        !readCards(in, snap.hand) ||
        !readCards(in, snap.discardPile)) {
        return false;
    }

    uint32_t jCount = 0;
    if (!readPod(in, jCount) || jCount > 16) return false;
    for (uint32_t i = 0; i < jCount; ++i) {
        uint16_t jid = 0;
        if (!readPod(in, jid) || jid >= static_cast<uint16_t>(JokerId::Count)) return false;
        snap.jokers.push_back(JokerInstance{static_cast<JokerId>(jid)});
    }

    uint32_t cCount = 0;
    if (!readPod(in, cCount) || cCount > 16) return false;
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
        snap.shopOffers.push_back(offer);
    }

    outGame.restoreFromSnapshot(snap);
    return true;
}

} // namespace balatro
