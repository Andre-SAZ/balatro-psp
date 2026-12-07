#include "../src/core/blind.hpp"
#include "../src/core/card.hpp"
#include "../src/core/consumable.hpp"
#include "../src/core/game_state.hpp"
#include "../src/core/joker.hpp"
#include "../src/core/localization.hpp"
#include "../src/core/poker_hand.hpp"
#include "../src/core/ra_state.hpp"
#include "../src/core/save_manager.hpp"

#include <cassert>
#include <iostream>
#include <set>
#include <vector>

using namespace balatro;

static Card makeCard(Rank r, Suit s, Enhancement enh = Enhancement::None) {
    Card c{};
    c.rank = r;
    c.suit = s;
    c.enhancement = enh;
    return c;
}

int main() {
    auto levels = createDefaultHandLevels();

    // 1. High Card: only highest card scores
    {
        std::vector<Card> cards = {
            makeCard(Rank::Two, Suit::Hearts),
            makeCard(Rank::King, Suit::Spades),
            makeCard(Rank::Seven, Suit::Diamonds)
        };
        auto sb = calculateHandScore(cards, levels);
        assert(sb.eval.type == HandType::HighCard);
        assert(sb.eval.scoringIndices.size() == 1);
        assert(sb.eval.scoringIndices[0] == 1);
        assert(sb.finalChips == 15);
        assert(sb.finalMult == 1);
        assert(sb.totalScore == 15);
    }

    // 2. Pair of Aces + kicker
    {
        std::vector<Card> cards = {
            makeCard(Rank::Ace, Suit::Hearts),
            makeCard(Rank::Five, Suit::Clubs),
            makeCard(Rank::Ace, Suit::Spades)
        };
        auto sb = calculateHandScore(cards, levels);
        assert(sb.eval.type == HandType::Pair);
        assert(sb.finalChips == 32);
        assert(sb.finalMult == 2);
        assert(sb.totalScore == 64);
    }

    // 3. Ace-low Straight (A-2-3-4-5) & Royal Flush
    {
        auto st = calculateHandScore({
            makeCard(Rank::Ace, Suit::Hearts),
            makeCard(Rank::Two, Suit::Clubs),
            makeCard(Rank::Three, Suit::Diamonds),
            makeCard(Rank::Four, Suit::Spades),
            makeCard(Rank::Five, Suit::Hearts)
        }, levels);
        assert(st.eval.type == HandType::Straight);
        assert(st.totalScore == 220);

        auto rf = calculateHandScore({
            makeCard(Rank::Ten, Suit::Spades),
            makeCard(Rank::Jack, Suit::Spades),
            makeCard(Rank::Queen, Suit::Spades),
            makeCard(Rank::King, Suit::Spades),
            makeCard(Rank::Ace, Suit::Spades)
        }, levels);
        assert(rf.eval.type == HandType::RoyalFlush);
        assert(rf.totalScore == 151 * 8);
    }

    // 4. Strict Left-to-Right Joker ordering test!
    // Pair of Kings (base 10+10+10 = 30 chips, base 2 mult)
    // Order A: [Joker (+4 Mult), TheDuo (X2 Mult)] => (2 + 4) * 2 = 12 Mult
    // Order B: [TheDuo (X2 Mult), Joker (+4 Mult)] => (2 * 2) + 4 = 8 Mult
    {
        std::vector<Card> pairKings = {
            makeCard(Rank::King, Suit::Hearts),
            makeCard(Rank::King, Suit::Clubs)
        };
        auto sbA = calculateHandScore(pairKings, levels,
            {JokerInstance{JokerId::Joker}, JokerInstance{JokerId::TheDuo}});
        assert(sbA.finalChips == 30);
        assert(sbA.finalMult == 12);
        assert(sbA.totalScore == 360);
        assert(sbA.jokerEvents.size() == 2);

        auto sbB = calculateHandScore(pairKings, levels,
            {JokerInstance{JokerId::TheDuo}, JokerInstance{JokerId::Joker}});
        assert(sbB.finalChips == 30);
        assert(sbB.finalMult == 8);
        assert(sbB.totalScore == 240);
    }

    // 5. Per-card Joker hook test (Lusty Joker +3 Mult per Heart + Scary Face +30 Chips per Face)
    {
        std::vector<Card> pairKings = {
            makeCard(Rank::King, Suit::Hearts),
            makeCard(Rank::King, Suit::Clubs)
        };
        auto sb = calculateHandScore(pairKings, levels,
            {JokerInstance{JokerId::LustyJoker}, JokerInstance{JokerId::ScaryFace}});
        // Chips: 10 + 10 + 30 (KH) + 10 + 30 (KC) = 90; Mult: 2 + 3 (KH) = 5
        assert(sb.finalChips == 90);
        assert(sb.finalMult == 5);
        assert(sb.totalScore == 450);
    }

    // 6. Consumables (Planet + Tarot) & Shop flow
    {
        GameState gs;
        gs.startNewRun(99u);

        // Add & use Mercury (Pair -> Lvl 2)
        assert(gs.addConsumable(ConsumableId::Mercury));
        assert(gs.useConsumable(0));
        assert(gs.consumables().empty());
        assert(gs.handLevels()[static_cast<size_t>(HandType::Pair)].level == 2);

        // Add & use The Empress on 2 selected cards -> Mult enhancement persists in fullDeck
        assert(gs.addConsumable(ConsumableId::TheEmpress));
        int cardId0 = gs.hand()[0].id;
        assert(gs.toggleSelectCard(0));
        assert(gs.toggleSelectCard(1));
        assert(gs.useConsumable(0));
        assert(gs.hand()[0].enhancement == Enhancement::Mult);
        bool foundInDeck = false;
        for (const auto& c : gs.fullDeck()) {
            if (c.id == cardId0 && c.enhancement == Enhancement::Mult) foundInDeck = true;
        }
        assert(foundInDeck);

        // Enter shop, verify 4 offers, test Hermit & buy & sell
        gs.enterShop();
        assert(gs.phase() == GamePhase::Shop);
        assert(gs.shopOffers().size() == 4);
        assert(gs.addConsumable(ConsumableId::TheHermit));
        int moneyBefore = gs.money();
        assert(gs.useConsumable(0));
        assert(gs.money() == moneyBefore * 2);

        // Buy offer 0 (if affordable) and sell if joker
        if (gs.money() >= gs.shopOffers()[0].price) {
            assert(gs.buyShopOffer(0));
            assert(gs.shopOffers()[0].sold);
            assert(gs.jokers().size() == 1);
            assert(gs.sellJoker(0));
            assert(gs.jokers().empty());
        }
    }

    // 7. Joker reordering & Boss Blind debuffs
    {
        GameState gs;
        gs.startNewRun(77u, DeckType::Blue);
        assert(gs.maxHands() == 5);
        assert(gs.addJoker(JokerId::Joker));
        assert(gs.addJoker(JokerId::TheDuo));
        assert(gs.moveJokerRight(0));
        assert(gs.jokers()[0].id == JokerId::TheDuo);
        assert(gs.jokers()[1].id == JokerId::Joker);
        assert(gs.moveJokerLeft(1));
        assert(gs.jokers()[0].id == JokerId::Joker);

        // Ante 2 Boss = The Club (all Clubs debuffed)
        gs.startBlind(2, BlindType::Boss);
        assert(gs.blindInfo().bossEffect == BossEffect::TheClub);
        for (const auto& c : gs.hand()) {
            if (c.suit == Suit::Clubs) assert(c.debuffed);
            else assert(!c.debuffed);
        }

        // Ante 3 Boss = The Psychic (must play 5 cards)
        gs.startBlind(3, BlindType::Boss);
        assert(gs.blindInfo().bossEffect == BossEffect::ThePsychic);
        assert(gs.toggleSelectCard(0));
        assert(!gs.canPlay()); // Only 1 selected
        for (int i = 1; i < 5; ++i) assert(gs.toggleSelectCard(i));
        assert(gs.canPlay());  // 5 selected -> valid!

        // Ante 6 Boss = The Manacle (-1 hand size)
        gs.startBlind(6, BlindType::Boss);
        assert(gs.blindInfo().bossEffect == BossEffect::TheManacle);
        assert(gs.hand().size() == 7);

        // Verify all 150 Jokers are registered and Blueprint copies right Joker
        assert(totalJokerCount() == 150);
        auto bpScore = calculateHandScore({
            makeCard(Rank::King, Suit::Hearts),
            makeCard(Rank::King, Suit::Clubs)
        }, levels, {JokerInstance{JokerId::J_Blueprint}, JokerInstance{JokerId::Joker}});
        assert(bpScore.finalMult == 2 + 4 + 4);
    }

    // 8. Dual Save System (Roguelite Profile + Mid-Run Save)
    {
        SaveManager sm("/tmp/balatro_psp_test_saves");
        sm.deleteRunSave();
        assert(!sm.hasRunSave());

        ProfileData prof{};
        prof.totalRuns = 5;
        prof.totalWins = 2;
        prof.bestAnte = 8;
        prof.bestHandScore = 123456;
        prof.deckWins[static_cast<std::size_t>(DeckType::Blue)] = 1;
        prof.markJokerDiscovered(JokerId::J_Blueprint);
        prof.markConsumableDiscovered(ConsumableId::Mercury);
        assert(sm.saveProfile(prof));

        ProfileData loadedProf{};
        assert(sm.loadProfile(loadedProf));
        assert(loadedProf.totalRuns == 5);
        assert(loadedProf.totalWins == 2);
        assert(loadedProf.bestAnte == 8);
        assert(loadedProf.bestHandScore == 123456);
        assert(loadedProf.deckWins[static_cast<std::size_t>(DeckType::Blue)] == 1);
        assert(loadedProf.discoveredJokerCount() == 1);
        assert(loadedProf.discoveredConsumableCount() == 1);

        GameState gs;
        gs.startNewRun(321u, DeckType::Yellow);
        assert(gs.addJoker(JokerId::J_Blueprint));
        assert(gs.addJoker(JokerId::TheDuo));
        assert(gs.addConsumable(ConsumableId::Mercury));
        gs.upgradeHandLevel(HandType::Flush, 3);
        assert(sm.saveRun(gs));
        assert(sm.hasRunSave());

        auto preview = sm.peekRunSave();
        assert(preview.valid);
        assert(preview.deckType == DeckType::Yellow);
        assert(preview.money == 14);

        GameState restored;
        assert(sm.loadRun(restored));
        assert(restored.deckType() == DeckType::Yellow);
        assert(restored.money() == 14);
        assert(restored.jokers().size() == 2);
        assert(restored.jokers()[0].id == JokerId::J_Blueprint);
        assert(restored.jokers()[1].id == JokerId::TheDuo);
        assert(restored.consumables().size() == 1);
        assert(restored.consumables()[0] == ConsumableId::Mercury);
        assert(restored.handLevels()[static_cast<std::size_t>(HandType::Flush)].level == 4);

        sm.deleteRunSave();
        assert(!sm.hasRunSave());
    }

    // 7. All 20 Challenges + RetroAchievements static RAM block test
    {
        assert(static_cast<int>(ChallengeId::Count) == 21); // None + 20 Challenges
        for (int c = 1; c < static_cast<int>(ChallengeId::Count); ++c) {
            GameState cg;
            const auto ch = static_cast<ChallengeId>(c);
            cg.startNewRun(777u + static_cast<uint32_t>(c), DeckType::Red, false, StakeId::White, ch);
            assert(cg.challenge() == ch);
            assert(getChallengeDef(ch).name[0] != '\0');
        }
        // Verify specific new challenge mechanics
        {
            GameState medusa;
            medusa.startNewRun(101u, DeckType::Red, false, StakeId::White, ChallengeId::Medusa);
            int stoneCount = 0;
            for (const Card& c : medusa.fullDeck()) if (c.enhancement == Enhancement::Stone) ++stoneCount;
            assert(stoneCount == 13); // 12 face cards (4*3) + 1 added by Marble Joker on Blind 1 start
            assert(medusa.jokers().size() == 1 && medusa.jokers()[0].id == JokerId::J_Marble && medusa.jokers()[0].eternal);
        }
        {
            GameState gn;
            gn.startNewRun(202u, DeckType::Red, false, StakeId::White, ChallengeId::GoldenNeedle);
            assert(gn.handsLeft() == 1 && gn.discardsLeft() == 6 && gn.money() == 11);
            assert(gn.toggleSelectCard(0));
            assert(gn.discardSelectedHand());
            assert(gn.money() == 10);
        }
        {
            GameState cruelty;
            cruelty.startNewRun(303u, DeckType::Red, false, StakeId::White, ChallengeId::Cruelty);
            assert(cruelty.maxJokerSlots() == 3);
            assert(cruelty.blindInfo().rewardMoney == 0);
        }
        {
            GameState fiveCard;
            fiveCard.startNewRun(404u, DeckType::Red, false, StakeId::White, ChallengeId::FiveCardDraw);
            assert(fiveCard.maxJokerSlots() == 7);
            assert(fiveCard.hand().size() == 5);
        }
        // RAState mirror test
        {
            GameState rg;
            rg.startNewRun(555u, DeckType::Blue, false, StakeId::Gold, ChallengeId::Inflation);
            ProfileData rp;
            rp.recordWin(DeckType::Blue, StakeId::Gold, ChallengeId::Inflation);
            assert(rp.isChallengeCompleted(ChallengeId::Inflation));
            assert(rp.completedChallengeCount() == 1);

            assert(rg.toggleSelectCard(0));
            rg.playSelectedHand();

            volatile RAState ra{};
            syncRAState(ra, rg, rp, false, 1, 42);
            assert(ra.magic == 0x41524C42u);
            assert(ra.endMagic == 0x444E4542u);
            assert(ra.version == 2u);
            assert(ra.frameCounter == 42u);
            assert(ra.deckId == static_cast<uint8_t>(DeckType::Blue));
            assert(ra.stakeId == static_cast<uint8_t>(StakeId::Gold));
            assert(ra.challengeId == static_cast<uint8_t>(ChallengeId::Inflation));
            assert(ra.profileTotalWins == 1u);
            assert(ra.profileCompletedChallengesMask == rp.completedChallengesMask);
            assert(ra.victoryCountThisSession == 1u);
            assert(ra.ownedJokerIds[0] == static_cast<uint8_t>(JokerId::J_CreditCard) + 1u);
            assert(ra.ownedJokerIds[1] == 0u);
            assert(ra.playedHandCount == 1u);
            assert(ra.playedCardRank[0] >= 1u && ra.playedCardRank[0] <= 13u);
            assert(ra.playedCardRank[1] == 0u);
            assert(!rg.lastPayoutLines().empty() || rg.phase() != GamePhase::RoundWon);

            // Multi-slot Profile & permanent Unlock All flag test
            SaveManager slotSm("/tmp/balatro_psp_slot_test");
            slotSm.deleteSlot(0);
            slotSm.deleteSlot(1);
            slotSm.deleteSlot(2);

            slotSm.setActiveSlot(1); // P2
            assert(slotSm.loadActiveSlot() == 1);
            ProfileData p2{};
            p2.totalWins = 7;
            p2.setUnlockAll(true);
            assert(p2.areAchievementsDisabled());
            p2.setUnlockAll(false); // Even after turning Unlock All OFF, unlockAllUsed stays true!
            assert(!p2.unlockAll);
            assert(p2.unlockAllUsed);
            assert(p2.areAchievementsDisabled());
            assert(slotSm.saveProfile(p2));

            ProfileData p2Loaded{};
            assert(slotSm.loadProfileInSlot(1, p2Loaded));
            assert(p2Loaded.totalWins == 7);
            assert(!p2Loaded.unlockAll);
            assert(p2Loaded.unlockAllUsed);
            assert(p2Loaded.areAchievementsDisabled());

            syncRAState(ra, rg, p2Loaded, false, 1, 43);
            assert(ra.unlockAllFlag == 1u);

            // P1 remains clean and independent
            slotSm.setActiveSlot(0);
            ProfileData p1{};
            p1.totalWins = 3;
            assert(!p1.areAchievementsDisabled());
            assert(slotSm.saveProfile(p1));
            ProfileData p1Loaded{};
            assert(slotSm.loadProfileInSlot(0, p1Loaded));
            assert(p1Loaded.totalWins == 3);
            assert(!p1Loaded.areAchievementsDisabled());
            syncRAState(ra, rg, p1Loaded, false, 1, 44);
            assert(ra.unlockAllFlag == 0u);

            slotSm.deleteSlot(0);
            slotSm.deleteSlot(1);

            // Verify all 150 Joker names & descriptions are clean (no raw "j_" names or "?" placeholders)
            for (int jid = 0; jid < totalJokerCount(); ++jid) {
                const JokerDef& jd = getJokerDef(static_cast<JokerId>(jid));
                assert(jd.name != nullptr && jd.name[0] != '\0');
                assert(!(jd.name[0] == 'j' && jd.name[1] == '_'));
                assert(std::string(jd.description).find('?') == std::string::npos);
                assert(std::string(jd.description).find("...") == std::string::npos);
            }

            // Verify Constellation scales X0.1 Mult on Planet use
            GameState cg;
            cg.startNewRun(999u, DeckType::Red);
            assert(cg.addJoker(JokerId::J_Constellation));
            assert(cg.jokers()[0].xMultHundredths == 100);
            assert(cg.addConsumable(ConsumableId::Mercury));
            assert(cg.useConsumable(0));
            assert(cg.jokers()[0].xMultHundredths == 110);

            // Verify Consumable reordering & canUseConsumable
            assert(cg.addConsumable(ConsumableId::TheEmpress));
            assert(cg.addConsumable(ConsumableId::Pluto));
            assert(!cg.canUseConsumable(0)); // TheEmpress needs 1-2 selected cards in hand
            assert(cg.canUseConsumable(1));  // Pluto (Planet) is always usable
            assert(cg.moveConsumableRight(0));
            assert(cg.consumables()[0] == ConsumableId::Pluto);
            assert(cg.consumables()[1] == ConsumableId::TheEmpress);
            assert(cg.moveConsumableLeft(1));
            assert(cg.consumables()[0] == ConsumableId::TheEmpress);

            // Verify Perkeo real Negative consumables + >16 consumables save/load (run.sav v10)
            {
                GameState pg;
                pg.startNewRun(4242u, DeckType::Red, false, StakeId::White, ChallengeId::None, "SEED1234");
                assert(pg.isSeeded());
                assert(pg.addJoker(JokerId::J_Perkeo));
                assert(pg.addConsumable(ConsumableId::Pluto));
                for (int k = 0; k < 18; ++k) {
                    pg.enterShop();
                    pg.openBlindSelectForNext(); // Perkeo creates Negative copy on leave shop
                }
                assert(pg.consumables().size() == 19);
                assert(!pg.isConsumableNegative(0));
                assert(pg.isConsumableNegative(1));
                assert(pg.maxConsumableSlots() == 2 + 18);

                SaveManager v10Sm("/tmp/balatro_psp_test_v10");
                assert(v10Sm.saveRun(pg));
                GameState pgLoaded;
                assert(v10Sm.loadRun(pgLoaded));
                assert(pgLoaded.isSeeded());
                assert(pgLoaded.consumables().size() == 19);
                assert(!pgLoaded.isConsumableNegative(0));
                assert(pgLoaded.isConsumableNegative(1));
                assert(pgLoaded.maxConsumableSlots() == 20);
                v10Sm.deleteRunSave();
            }

            // Verify Jokerless blocks Negative Jokers (0 Joker slots)
            {
                GameState jg;
                jg.startNewRun(555u, DeckType::Red, false, StakeId::White, ChallengeId::Jokerless);
                assert(jg.maxJokerSlots() == 0);
                assert(!jg.addJoker(JokerId::Joker, Edition::Negative));
                assert(jg.jokers().empty());
            }

            // Verify Challenge win does NOT increment Red Deck wins or unlock Stakes
            {
                ProfileData cp{};
                cp.recordWin(DeckType::Red, StakeId::White, ChallengeId::TheOmelette);
                assert(cp.totalWins == 1);
                assert(cp.isChallengeCompleted(ChallengeId::TheOmelette));
                assert(cp.deckWins[static_cast<std::size_t>(DeckType::Red)] == 0);
                assert(cp.deckMaxStake[static_cast<std::size_t>(DeckType::Red)] == 0);
                cp.highContrastCards = true;
                SaveManager hcSm("/tmp/balatro_psp_test_hc");
                assert(hcSm.saveProfile(cp));
                ProfileData cpLoaded{};
                assert(hcSm.loadProfile(cpLoaded));
                assert(cpLoaded.highContrastCards);
                hcSm.deleteSlot(0);
            }

            // Verify Boss Blind chip icons & Economy Tag sprite coordinates
            {
                assert(createBlindInfo(1, BlindType::Boss, BossEffect::TheHook).chipIconIndex == 7);
                assert(createBlindInfo(1, BlindType::Boss, BossEffect::TheWall).chipIconIndex == 9);
                assert(createBlindInfo(8, BlindType::Boss, BossEffect::CrimsonHeart).chipIconIndex == 25);
                assert(getSkipTagDef(SkipTagId::Economy).spriteCol == 4);
                assert(getSkipTagDef(SkipTagId::Economy).spriteRow == 3);
            }

            // Verify native PSP manual save slot container ("BSV1": profile + optional run)
            {
                ProfileData sp{};
                sp.totalRuns = 12;
                sp.totalWins = 4;
                sp.highContrastCards = true;
                sp.markJokerDiscovered(JokerId::J_Perkeo);

                GameState sg;
                sg.startNewRun(7777u, DeckType::Blue, false, StakeId::Red, ChallengeId::None);
                assert(sg.addJoker(JokerId::J_Perkeo));
                const std::string runBlob = SaveManager::encodeRun(sg);
                assert(!runBlob.empty());
                const std::string slotWithRun = SaveManager::encodeSlot(sp, runBlob);

                ProfileData outProf{};
                GameState outGame;
                std::string outRunBlob;
                bool hasRun = false;
                assert(SaveManager::decodeSlot(slotWithRun, outProf, outGame, outRunBlob, hasRun));
                assert(hasRun);
                assert(outProf.totalWins == 4);
                assert(outProf.highContrastCards);
                assert(outGame.deckType() == DeckType::Blue);
                assert(outGame.stake() == StakeId::Red);
                assert(outGame.jokers().size() == 1 && outGame.jokers()[0].id == JokerId::J_Perkeo);

                // Profile-only slot (no active run)
                const std::string slotProfOnly = SaveManager::encodeSlot(sp, "");
                ProfileData outProf2{};
                GameState outGame2;
                std::string outRunBlob2;
                bool hasRun2 = true;
                assert(SaveManager::decodeSlot(slotProfOnly, outProf2, outGame2, outRunBlob2, hasRun2));
                assert(!hasRun2);
                assert(outProf2.totalRuns == 12);

                // Corrupted container rejected cleanly
                assert(!SaveManager::decodeSlot("BAD!", outProf2, outGame2, outRunBlob2, hasRun2));
            }

            // Verify manual hand card reordering (for Death "turn left into right") + Shop Buy & Use
            {
                GameState hg;
                hg.startNewRun(1357u, DeckType::Red);
                assert(hg.hand().size() >= 2);
                const int id0 = hg.hand()[0].id;
                const int id1 = hg.hand()[1].id;
                assert(!hg.moveHandCardLeft(0));
                assert(hg.moveHandCardRight(0));
                assert(hg.hand()[0].id == id1 && hg.hand()[1].id == id0);
                assert(hg.moveHandCardLeft(1));
                assert(hg.hand()[0].id == id0 && hg.hand()[1].id == id1);

                // Shop Buy & Use works for a Planet even when consumable slots are full
                hg.enterShop();
                assert(hg.addConsumable(ConsumableId::TheEmpress));
                assert(hg.addConsumable(ConsumableId::TheEmpress));
                int planetIdx = -1;
                for (int i = 0; i < static_cast<int>(hg.shopOffers().size()); ++i) {
                    const auto& o = hg.shopOffers()[i];
                    if (!o.sold && o.type == ShopOffer::Type::Consumable &&
                        getConsumableDef(o.consumableId).kind == ConsumableKind::Planet) {
                        planetIdx = i;
                        break;
                    }
                }
                assert(planetIdx >= 0);
                assert(hg.canBuyAndUseShopOffer(planetIdx));
                const ConsumableId pid = hg.shopOffers()[planetIdx].consumableId;
                const HandType ht = getConsumableDef(pid).targetHand;
                const int lvBefore = hg.handLevels()[static_cast<size_t>(ht)].level;
                assert(hg.buyAndUseShopOffer(planetIdx));
                assert(hg.shopOffers()[planetIdx].sold);
                assert(hg.handLevels()[static_cast<size_t>(ht)].level == lvBefore + 1);
                assert(hg.consumables().size() == 2); // did not leak into consumables tray
            }

            // Verify multi-language localization (PT-BR, ES, EN fallback) + profile.language persistence
            {
                auto& loc = Localization::instance();
                loc.setLanguage(Language::PortugueseBR);
                assert(loc.language() == Language::PortugueseBR);
                assert(loc.loadedEntryCount() >= 800);
                assert(std::string(trIdx("joker", 0, "name", "Joker")) == "Coringa");
                assert(std::string(tr("ui.options", "OPTIONS")) == "OP\xC3\x87\xC3\x95""ES");
                assert(std::string(tr("ui.nonexistent_key_xyz", "FallbackEN")) == "FallbackEN");

                loc.setLanguage(Language::Spanish);
                assert(loc.language() == Language::Spanish);
                assert(loc.loadedEntryCount() >= 800);
                assert(std::string(trIdx("joker", 0, "name", "Joker")) == "Comod\xC3\xADn");
                assert(std::string(tr("ui.options", "OPTIONS")) == "OPC.");
                assert(std::string(tr("ui.collection", "COLLECTION")) == "COLECCI\xC3\x93N");

                loc.setLanguage(Language::English);
                assert(loc.language() == Language::English);
                assert(loc.loadedEntryCount() == 0);
                assert(std::string(trIdx("joker", 0, "name", "Joker")) == "Joker");

                ProfileData lp{};
                lp.language = static_cast<uint8_t>(Language::PortugueseBR);
                const std::string blob = SaveManager::encodeSlot(lp, "");
                ProfileData lpOut{};
                GameState dummyGame;
                std::string dummyRun;
                bool hasRun = false;
                assert(SaveManager::decodeSlot(blob, lpOut, dummyGame, dummyRun, hasRun));
                assert(lpOut.language == static_cast<uint8_t>(Language::PortugueseBR));
            }
        }
    }

    std::cout << "ALL CORE + JOKER + CONSUMABLE + SHOP + SAVE + I18N + 20 CHALLENGES + RA TESTS PASSED!" << std::endl;
    return 0;
}
