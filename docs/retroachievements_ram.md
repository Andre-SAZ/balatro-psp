# Balatro PSP — RetroAchievements RAM Map (`v1.1+`)

To make authoring a RetroAchievements set straightforward without chasing pointer chains, **Balatro PSP** mirrors all achievement-relevant game, Joker, played-hand, and profile state every frame into a single flat, 16-byte-aligned 208-byte static struct (`balatro::RAState`, defined in `src/core/ra_state.hpp`).

## Locating the Block in PSP RAM (`v1.1+`)
- **ELF Symbol**: `g_balatroRAState`
- **PSP Virtual Address (`v1.1+`)**: `0x08F00000 (permanently pinned via linker script)`
- **RetroAchievements (PPSSPP / rcheevos) Address**: `0x00F00000` *(PSP RAM base `0x08000000`)*
- **Signature Scan Fallback**: Search for the 4-byte ASCII signature **`BLRA`** (`42 4C 52 41` / little-endian `0x41524C42`) with end sentinel **`BEND`** (`42 45 4E 44` / `0x444E4542`) at `+0xCC`.

## Byte-by-Byte Layout (`sizeof == 208` / `0xD0` bytes)

| Offset | RA Addr (`v1.1+`) | Type | Field | Notes |
| --- | --- | --- | --- | --- |
| `+0x00` | `0x00F00000` | `uint32` | `magic` | Always `0x41524C42` (`"BLRA"`) |
| `+0x04` | `0x00F00004` | `uint32` | `version` | `2` (`v1.1+`) |
| `+0x08` | `0x00F00008` | `uint32` | `frameCounter` | Increments every frame |
| `+0x0C` | `0x00F0000C` | `uint8` | `phase` | `0`=MainMenu, `1`=DeckSelect, `2`=Collection, `3`=BlindSelect, `4`=Playing, `5`=RoundWon, `6`=Shop, `7`=GameOver, `8`=BoosterPack, `9`=Victory |
| `+0x0D` | `0x00F0000D` | `uint8` | `inRun` | `1` while inside an active run, `0` in lobby |
| `+0x0E` | `0x00F0000E` | `uint8` | `isSeeded` | `1` if custom seed was entered (guard for unseeded achievements) |
| `+0x0F` | `0x00F0000F` | `uint8` | `endlessMode` | `1` when continuing past Ante 8 |
| `+0x10` | `0x00F00010` | `uint8` | `deckId` | `0`=Red .. `14`=Erratic |
| `+0x11` | `0x00F00011` | `uint8` | `stakeId` | `0`=White .. `7`=Gold |
| `+0x12` | `0x00F00012` | `uint8` | `challengeId` | `0`=Standard Run, `1..20`=Challenges (see below) |
| `+0x13` | `0x00F00013` | `uint8` | `blindType` | `0`=Small, `1`=Big, `2`=Boss |
| `+0x14` | `0x00F00014` | `uint8` | `bossEffectId` | `BossEffect` enum (`0`=None, `1..28`=Boss Blinds) |
| `+0x15` | `0x00F00015` | `uint8` | `handsLeft` | Hands remaining in current Blind |
| `+0x16` | `0x00F00016` | `uint8` | `discardsLeft` | Discards remaining in current Blind |
| `+0x17` | `0x00F00017` | `uint8` | `jokerCount` | Currently owned Jokers |
| `+0x18` | `0x00F00018` | `uint8` | `consumableCount` | Currently held Consumables |
| `+0x19` | `0x00F00019` | `uint8` | `voucherCount` | Owned Vouchers in current run |
| `+0x1A` | `0x00F0001A` | `uint8` | `lastHandType` | `HandType` enum (`1`=HighCard .. `13`=FlushFive) |
| `+0x1B` | `0x00F0001B` | `uint8` | `unlockAllFlag` | `1` if Profile "Unlock All" toggle is enabled |
| `+0x1C` | `0x00F0001C` | `int32` | `ante` | Current Ante (`1..8+`) |
| `+0x20` | `0x00F00020` | `int32` | `money` | Current money (signed, can be negative with Credit Card) |
| `+0x24` | `0x00F00024` | `uint32` | `deckSize` | Total cards in full deck |
| `+0x28` | `0x00F00028` | `uint32` | `roundScoreLo` | Low 32 bits of current round score |
| `+0x2C` | `0x00F0002C` | `uint32` | `roundScoreHi` | High 32 bits of current round score |
| `+0x30` | `0x00F00030` | `uint32` | `blindTargetLo` | Low 32 bits of Blind target score |
| `+0x34` | `0x00F00034` | `uint32` | `blindTargetHi` | High 32 bits of Blind target score |
| `+0x38` | `0x00F00038` | `uint32` | `lastHandScoreLo` | Low 32 bits of last played hand score |
| `+0x3C` | `0x00F0003C` | `uint32` | `lastHandScoreHi` | High 32 bits of last played hand score |
| `+0x40` | `0x00F00040` | `int32` | `lastHandChips` | Final chips of last played hand |
| `+0x44` | `0x00F00044` | `int32` | `lastHandMult` | Final mult of last played hand |
| `+0x48` | `0x00F00048` | `uint32` | `ownedVouchersMask` | Bitmask of owned `VoucherId` (24 bits) |
| `+0x4C` | `0x00F0004C` | `uint32` | `profileTotalRuns` | Lifetime runs started |
| `+0x50` | `0x00F00050` | `uint32` | `profileTotalWins` | Lifetime Ante 8 victories |
| `+0x54` | `0x00F00054` | `uint32` | `profileTotalHandsPlayed` | Lifetime hands played (increments on every played hand) |
| `+0x58` | `0x00F00058` | `uint32` | `profileBestAnte` | Highest Ante reached |
| `+0x5C` | `0x00F0005C` | `uint32` | `profileBestHandScoreLo` | Low 32 bits of best single hand score |
| `+0x60` | `0x00F00060` | `uint32` | `profileBestHandScoreHi` | High 32 bits of best single hand score |
| `+0x64` | `0x00F00064` | `uint32` | `profileCompletedChallengesMask` | Bit `(challengeId - 1)` set when beaten (20 bits) |
| `+0x68` | `0x00F00068` | `uint16` | `profileDiscoveredJokers` | Discovered Jokers (`0..150`) |
| `+0x6A` | `0x00F0006A` | `uint16` | `profileDiscoveredConsumables` | Discovered Consumables (`0..52`) |
| `+0x6C` | `0x00F0006C` | `uint8[15]` | `profileDeckMaxStake` | Per-deck max Stake (`0..7` unlocked, `8` = Gold beaten) |
| `+0x7B` | `0x00F0007B` | `uint8` | `victoryCountThisSession` | Increments on every Ante 8 Boss win during the session |
| `+0x7C` | `0x00F0007C` | `uint8[20]` | `ownedJokerIds` | **Owned Jokers array (20 slots)**: `0` = empty, `1..150` = Joker ID (see table below) |
| `+0x90` | `0x00F00090` | `uint8[20]` | `ownedJokerEditions` | Edition per Joker slot: `0`=Base, `1`=Foil, `2`=Holo, `3`=Polychrome, `4`=Negative |
| `+0xA4` | `0x00F000A4` | `uint8` | `playedHandCount` | Number of cards in last played hand (`0..5`) |
| `+0xA5` | `0x00F000A5` | `uint8[5]` | `playedCardRank` | Rank per played card: `0`=empty, `1`=2, `2`=3 .. `9`=10, `10`=J, `11`=Q, `12`=K, `13`=Ace |
| `+0xAA` | `0x00F000AA` | `uint8[5]` | `playedCardSuit` | Suit per played card: `0`=Spades, `1`=Hearts, `2`=Clubs, `3`=Diamonds |
| `+0xAF` | `0x00F000AF` | `uint8[5]` | `playedCardEnhancement` | Enhancement: `0`=None, `1`=Bonus, `2`=Mult, `3`=Wild, `4`=Glass, `5`=Steel, `6`=Stone, `7`=Gold, `8`=Lucky |
| `+0xB4` | `0x00F000B4` | `uint8[5]` | `playedCardEdition` | Edition: `0`=Base, `1`=Foil, `2`=Holo, `3`=Polychrome, `4`=Negative |
| `+0xB9` | `0x00F000B9` | `uint8[5]` | `playedCardSeal` | Seal: `0`=None, `1`=Red, `2`=Blue, `3`=Gold, `4`=Purple |
| `+0xBE` | `0x00F000BE` | `uint8[6]` | `ownedConsumableIds` | Held Consumables (6 slots): `0` = empty, `1..52` = `ConsumableId + 1` |
| `+0xC4` | `0x00F000C4` | `uint8[8]` | `reserved` | Reserved (`0`) |
| `+0xCC` | `0x00F000CC` | `uint32` | `endMagic` | Always `0x444E4542` (`"BEND"`) |

## Challenge IDs (`1..20`)
1. The Omelette · 2. 15 Minute City · 3. Rich get Richer · 4. On a Knife's Edge · 5. X-Ray Vision · 6. Mad World · 7. Luxury Tax · 8. Non-Perishable · 9. Medusa · 10. Double or Nothing · 11. Typecast · 12. Inflation · 13. Bram Poker · 14. Fragile · 15. Monolith · 16. Blast Off · 17. Five-Card Draw · 18. Golden Needle · 19. Cruelty · 20. Jokerless

## Owned Joker IDs (`ownedJokerIds[20]` at `0x00F0007C`)
`0` = Empty slot · `1..150` = Joker ID (`static_cast<uint8_t>(JokerId) + 1`):

| ID | Joker | ID | Joker | ID | Joker |
| --- | --- | --- | --- | --- | --- |
| `1` | Joker | `51` | DNA | `101` | Walkie Talkie |
| `2` | Greedy Joker | `52` | Splash | `102` | Seltzer |
| `3` | Lusty Joker | `53` | Blue Joker | `103` | Castle |
| `4` | Wrathful Joker | `54` | Sixth Sense | `104` | Smiley Face |
| `5` | Gluttonous Joker | `55` | Constellation | `105` | Campfire |
| `6` | Jolly Joker | `56` | Hiker | `106` | Golden Ticket |
| `7` | Zany Joker | `57` | Faceless Joker | `107` | Mr. Bones |
| `8` | Mad Joker | `58` | Green Joker | `108` | Acrobat |
| `9` | Crazy Joker | `59` | Superposition | `109` | Sock and Buskin |
| `10` | Droll Joker | `60` | To Do List | `110` | Swashbuckler |
| `11` | Sly Joker | `61` | Cavendish | `111` | Troubadour |
| `12` | Wily Joker | `62` | Card Sharp | `112` | Certificate |
| `13` | Clever Joker | `63` | Red Card | `113` | Smeared Joker |
| `14` | Devious Joker | `64` | Madness | `114` | Throwback |
| `15` | Crafty Joker | `65` | Square Joker | `115` | Hanging Chad |
| `16` | Half Joker | `66` | Seance | `116` | Rough Gem |
| `17` | Joker Stencil | `67` | Riff-Raff | `117` | Bloodstone |
| `18` | Four Fingers | `68` | Vampire | `118` | Arrowhead |
| `19` | Mime | `69` | Shortcut | `119` | Onyx Agate |
| `20` | Credit Card | `70` | Hologram | `120` | Glass Joker |
| `21` | Ceremonial Dagger | `71` | Vagabond | `121` | Showman |
| `22` | Banner | `72` | Baron | `122` | Flower Pot |
| `23` | Mystic Summit | `73` | Cloud 9 | `123` | Blueprint |
| `24` | Marble Joker | `74` | Rocket | `124` | Wee Joker |
| `25` | Loyalty Card | `75` | Obelisk | `125` | Merry Andy |
| `26` | 8 Ball | `76` | Midas Mask | `126` | Oops! All 6s |
| `27` | Misprint | `77` | Luchador | `127` | The Idol |
| `28` | Dusk | `78` | Photograph | `128` | Seeing Double |
| `29` | Raised Fist | `79` | Gift Card | `129` | Matador |
| `30` | Chaos the Clown | `80` | Turtle Bean | `130` | Hit the Road |
| `31` | Fibonacci | `81` | Erosion | `131` | The Duo |
| `32` | Steel Joker | `82` | Reserved Parking | `132` | The Trio |
| `33` | Scary Face | `83` | Mail-In Rebate | `133` | The Family |
| `34` | Abstract Joker | `84` | To the Moon | `134` | The Order |
| `35` | Delayed Gratification | `85` | Hallucination | `135` | The Tribe |
| `36` | Hack | `86` | Fortune Teller | `136` | Stuntman |
| `37` | Pareidolia | `87` | Juggler | `137` | Invisible Joker |
| `38` | Gros Michel | `88` | Drunkard | `138` | Brainstorm |
| `39` | Even Steven | `89` | Stone Joker | `139` | Satellite |
| `40` | Odd Todd | `90` | Golden Joker | `140` | Shoot the Moon |
| `41` | Scholar | `91` | Lucky Cat | `141` | Driver's License |
| `42` | Business Card | `92` | Baseball Card | `142` | Cartomancer |
| `43` | Supernova | `93` | Bull | `143` | Astronomer |
| `44` | Ride the Bus | `94` | Diet Cola | `144` | Burnt Joker |
| `45` | Space Joker | `95` | Trading Card | `145` | Bootstraps |
| `46` | Egg | `96` | Flash Card | `146` | Canio |
| `47` | Burglar | `97` | Popcorn | `147` | Triboulet |
| `48` | Blackboard | `98` | Spare Trousers | `148` | Yorick |
| `49` | Runner | `99` | Ancient Joker | `149` | Chicot |
| `50` | Ice Cream | `100` | Ramen | `150` | Perkeo |
