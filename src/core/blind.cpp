#include "blind.hpp"

namespace balatro {

int64_t getAnteBaseChips(int ante) {
    static constexpr int64_t kAnteBase[8] = {
        300, 800, 2000, 5000, 11000, 20000, 35000, 50000
    };
    if (ante <= 1) return kAnteBase[0];
    if (ante <= 8) return kAnteBase[ante - 1];

    int64_t score = kAnteBase[7];
    for (int a = 9; a <= ante; ++a) {
        score = score * 2 + (score / 5);
    }
    return score;
}

BlindInfo createBlindInfo(int ante, BlindType type) {
    BlindInfo info{};
    info.ante = ante < 1 ? 1 : ante;
    info.type = type;
    info.bossEffect = BossEffect::None;

    const int64_t base = getAnteBaseChips(info.ante);

    switch (type) {
        case BlindType::Small:
            info.name = "Small Blind";
            info.description = "No special effect";
            info.targetScore = base;
            info.rewardMoney = 3;
            info.chipIconIndex = 0;
            break;
        case BlindType::Big:
            info.name = "Big Blind";
            info.description = "1.5x Base Score";
            info.targetScore = (base * 3) / 2;
            info.rewardMoney = 4;
            info.chipIconIndex = 1;
            break;
        case BlindType::Boss: {
            static constexpr const char* kBossNames[8] = {
                "The Hook",
                "The Club",
                "The Psychic",
                "The Goad",
                "The Window",
                "The Manacle",
                "The Wall",
                "Violet Vessel"
            };
            static constexpr const char* kBossDescs[8] = {
                "Discards 2 random cards",
                "All Clubs are debuffed",
                "Must play 5 cards",
                "All Spades are debuffed",
                "All Diamonds are debuffed",
                "-1 Hand Size",
                "Extra Large Blind (4x)",
                "Very Large Blind (6x)"
            };
            static constexpr BossEffect kBossEffects[8] = {
                BossEffect::TheHook,
                BossEffect::TheClub,
                BossEffect::ThePsychic,
                BossEffect::TheGoad,
                BossEffect::TheWindow,
                BossEffect::TheManacle,
                BossEffect::TheWall,
                BossEffect::VioletVessel
            };
            const int idx = (info.ante - 1) % 8;
            info.name = kBossNames[idx];
            info.description = kBossDescs[idx];
            info.bossEffect = kBossEffects[idx];
            if (idx == 6) {
                info.targetScore = base * 4;
            } else if (idx == 7) {
                info.targetScore = base * 6;
            } else {
                info.targetScore = base * 2;
            }
            info.rewardMoney = 5;
            info.chipIconIndex = 2 + idx;
            break;
        }
    }

    return info;
}

bool isCardDebuffedByBlind(const Card& card, const BlindInfo& blind) {
    if (card.enhancement == Enhancement::Stone) return false;
    switch (blind.bossEffect) {
        case BossEffect::TheClub:
            return card.suit == Suit::Clubs || card.enhancement == Enhancement::Wild;
        case BossEffect::TheGoad:
            return card.suit == Suit::Spades || card.enhancement == Enhancement::Wild;
        case BossEffect::TheWindow:
            return card.suit == Suit::Diamonds || card.enhancement == Enhancement::Wild;
        default:
            return false;
    }
}

} // namespace balatro
