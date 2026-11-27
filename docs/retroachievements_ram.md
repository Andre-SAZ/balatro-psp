# Balatro PSP — RetroAchievements RAM Map (`v1.0`)

To make authoring a RetroAchievements set straightforward without chasing pointer chains, **Balatro PSP** mirrors all achievement-relevant game and profile state every frame into a single flat, 16-byte-aligned 128-byte static struct (`balatro::RAState`, defined in `src/core/ra_state.hpp`).

## Locating the Block in PSP RAM (`v1.0`)
- **ELF Symbol**: `g_balatroRAState`
- **PSP Virtual Address (`v1.0`)**: `0x08E29D60`
- **RetroAchievements (PPSSPP / rcheevos) Address**: `0x00E29D60` *(PSP RAM base `0x08000000`)*
- **Signature Scan Fallback**: Search for the 4-byte ASCII signature **`BLRA`** (`42 4C 52 41` / little-endian `0x41524C42`) with end sentinel **`BEND`** (`42 45 4E 44` / `0x444E4542`) at `+0x7C`.

## Byte-by-Byte Layout (`sizeof == 128` / `0x80` bytes)

| Offset | RA Addr (`v1.0`) | Type | Field | Notes |
| --- | --- | --- | --- | --- |
| `+0x00` | `0x00E29D60` | `uint32` | `magic` | Always `0x41524C42` (`"BLRA"`) |
| `+0x04` | `0x00E29D64` | `uint32` | `version` | `1` |
| `+0x08` | `0x00E29D68` | `uint32` | `frameCounter` | Increments every frame |
| `+0x0C` | `0x00E29D6C` | `uint8` | `phase` | `0`=MainMenu, `1`=DeckSelect, `2`=Collection, `3`=BlindSelect, `4`=Playing, `5`=RoundWon, `6`=Shop, `7`=GameOver, `8`=BoosterPack, `9`=Victory |
| `+0x0D` | `0x00E29D6D` | `uint8` | `inRun` | `1` while inside an active run, `0` in lobby |
| `+0x0E` | `0x00E29D6E` | `uint8` | `isSeeded` | `1` if custom seed was entered (guard for unseeded achievements) |
| `+0x0F` | `0x00E29D6F` | `uint8` | `endlessMode` | `1` when continuing past Ante 8 |
| `+0x10` | `0x00E29D70` | `uint8` | `deckId` | `0`=Red .. `14`=Erratic |
| `+0x11` | `0x00E29D71` | `uint8` | `stakeId` | `0`=White .. `7`=Gold |
| `+0x12` | `0x00E29D72` | `uint8` | `challengeId` | `0`=Standard Run, `1..20`=Challenges (see below) |
| `+0x13` | `0x00E29D73` | `uint8` | `blindType` | `0`=Small, `1`=Big, `2`=Boss |
| `+0x14` | `0x00E29D74` | `uint8` | `bossEffectId` | `BossEffect` enum (`0`=None, `1..28`=Boss Blinds) |
| `+0x15` | `0x00E29D75` | `uint8` | `handsLeft` | Hands remaining in current Blind |
| `+0x16` | `0x00E29D76` | `uint8` | `discardsLeft` | Discards remaining in current Blind |
| `+0x17` | `0x00E29D77` | `uint8` | `jokerCount` | Currently owned Jokers |
| `+0x18` | `0x00E29D78` | `uint8` | `consumableCount` | Currently held Consumables |
| `+0x19` | `0x00E29D79` | `uint8` | `voucherCount` | Owned Vouchers in current run |
| `+0x1A` | `0x00E29D7A` | `uint8` | `lastHandType` | `HandType` enum (`1`=HighCard .. `13`=FlushFive) |
| `+0x1B` | `0x00E29D7B` | `uint8` | `unlockAllFlag` | `1` if Profile "Unlock All" toggle is enabled |
| `+0x1C` | `0x00E29D7C` | `int32` | `ante` | Current Ante (`1..8+`) |
| `+0x20` | `0x00E29D80` | `int32` | `money` | Current money (signed, can be negative with Credit Card) |
| `+0x24` | `0x00E29D84` | `uint32` | `deckSize` | Total cards in full deck |
| `+0x28` | `0x00E29D88` | `uint32` | `roundScoreLo` | Low 32 bits of current round score |
| `+0x2C` | `0x00E29D8C` | `uint32` | `roundScoreHi` | High 32 bits of current round score |
| `+0x30` | `0x00E29D90` | `uint32` | `blindTargetLo` | Low 32 bits of Blind target score |
| `+0x34` | `0x00E29D94` | `uint32` | `blindTargetHi` | High 32 bits of Blind target score |
| `+0x38` | `0x00E29D98` | `uint32` | `lastHandScoreLo` | Low 32 bits of last played hand score |
| `+0x3C` | `0x00E29D9C` | `uint32` | `lastHandScoreHi` | High 32 bits of last played hand score |
| `+0x40` | `0x00E29DA0` | `int32` | `lastHandChips` | Final chips of last played hand |
| `+0x44` | `0x00E29DA4` | `int32` | `lastHandMult` | Final mult of last played hand |
| `+0x48` | `0x00E29DA8` | `uint32` | `ownedVouchersMask` | Bitmask of owned `VoucherId` (24 bits) |
| `+0x4C` | `0x00E29DAC` | `uint32` | `profileTotalRuns` | Lifetime runs started |
| `+0x50` | `0x00E29DB0` | `uint32` | `profileTotalWins` | Lifetime Ante 8 victories |
| `+0x54` | `0x00E29DB4` | `uint32` | `profileTotalHandsPlayed` | Lifetime hands played |
| `+0x58` | `0x00E29DB8` | `uint32` | `profileBestAnte` | Highest Ante reached |
| `+0x5C` | `0x00E29DBC` | `uint32` | `profileBestHandScoreLo` | Low 32 bits of best single hand score |
| `+0x60` | `0x00E29DC0` | `uint32` | `profileBestHandScoreHi` | High 32 bits of best single hand score |
| `+0x64` | `0x00E29DC4` | `uint32` | `profileCompletedChallengesMask` | Bit `(challengeId - 1)` set when beaten (20 bits) |
| `+0x68` | `0x00E29DC8` | `uint16` | `profileDiscoveredJokers` | Discovered Jokers (`0..150`) |
| `+0x6A` | `0x00E29DCA` | `uint16` | `profileDiscoveredConsumables` | Discovered Consumables (`0..52`) |
| `+0x6C` | `0x00E29DCC` | `uint8[15]` | `profileDeckMaxStake` | Per-deck max Stake (`0..7` unlocked, `8` = Gold beaten) |
| `+0x7B` | `0x00E29DDB` | `uint8` | `victoryCountThisSession` | Increments on every Ante 8 Boss win during the session |
| `+0x7C` | `0x00E29DDC` | `uint32` | `endMagic` | Always `0x444E4542` (`"BEND"`) |

## Challenge IDs (`1..20`)
1. The Omelette · 2. 15 Minute City · 3. Rich get Richer · 4. On a Knife's Edge · 5. X-Ray Vision · 6. Mad World · 7. Luxury Tax · 8. Non-Perishable · 9. Medusa · 10. Double or Nothing · 11. Typecast · 12. Inflation · 13. Bram Poker · 14. Fragile · 15. Monolith · 16. Blast Off · 17. Five-Card Draw · 18. Golden Needle · 19. Cruelty · 20. Jokerless
