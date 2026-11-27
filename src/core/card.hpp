#pragma once

#include <cstdint>

namespace balatro {

// Matches exact row order in Balatro's 8BitDeck.png (y = 0..3)
enum class Suit : uint8_t {
    Hearts = 0,
    Clubs = 1,
    Diamonds = 2,
    Spades = 3
};

// Matches exact column order in Balatro's 8BitDeck.png (x = 0..12)
enum class Rank : uint8_t {
    Two = 0,
    Three = 1,
    Four = 2,
    Five = 3,
    Six = 4,
    Seven = 5,
    Eight = 6,
    Nine = 7,
    Ten = 8,
    Jack = 9,
    Queen = 10,
    King = 11,
    Ace = 12
};

enum class Enhancement : uint8_t {
    None = 0,
    Bonus,
    Mult,
    Wild,
    Glass,
    Steel,
    Stone,
    Gold,
    Lucky
};

enum class Edition : uint8_t {
    Base = 0,
    Foil,
    Holographic,
    Polychrome,
    Negative
};

enum class Seal : uint8_t {
    None = 0,
    Gold,
    Red,
    Blue,
    Purple
};

struct Card {
    int id = 0;
    Suit suit = Suit::Spades;
    Rank rank = Rank::Ace;
    Enhancement enhancement = Enhancement::None;
    Edition edition = Edition::Base;
    Seal seal = Seal::None;
    int bonusChips = 0;
    bool selected = false;
    bool debuffed = false;
    bool faceDown = false;

    int baseChips() const {
        if (enhancement == Enhancement::Stone) {
            return 50;
        }
        switch (rank) {
            case Rank::Two:   return 2;
            case Rank::Three: return 3;
            case Rank::Four:  return 4;
            case Rank::Five:  return 5;
            case Rank::Six:   return 6;
            case Rank::Seven: return 7;
            case Rank::Eight: return 8;
            case Rank::Nine:  return 9;
            case Rank::Ten:
            case Rank::Jack:
            case Rank::Queen:
            case Rank::King:  return 10;
            case Rank::Ace:   return 11;
        }
        return 0;
    }

    int spriteCol() const { return static_cast<int>(rank); }
    int spriteRow() const { return static_cast<int>(suit); }

    bool isFaceCard() const {
        return rank == Rank::Jack || rank == Rank::Queen || rank == Rank::King;
    }

    const char* rankName() const {
        static constexpr const char* kNames[13] = {
            "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"
        };
        return kNames[static_cast<int>(rank)];
    }

    const char* suitName() const {
        static constexpr const char* kNames[4] = {
            "Hearts", "Clubs", "Diamonds", "Spades"
        };
        return kNames[static_cast<int>(suit)];
    }
};

} // namespace balatro
