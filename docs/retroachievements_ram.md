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
| `1` | j_joker | `51` | j_dna | `101` | j_walkie_talkie |
| `2` | j_greedy_joker | `52` | j_splash | `102` | j_selzer |
| `3` | j_lusty_joker | `53` | j_blue_joker | `103` | j_castle |
| `4` | j_wrathful_joker | `54` | j_sixth_sense | `104` | j_smiley |
| `5` | j_gluttenous_joker | `55` | j_constellation | `105` | j_campfire |
| `6` | j_jolly | `56` | j_hiker | `106` | j_ticket |
| `7` | j_zany | `57` | j_faceless | `107` | j_mr_bones |
| `8` | j_mad | `58` | j_green_joker | `108` | j_acrobat |
| `9` | j_crazy | `59` | j_superposition | `109` | j_sock_and_buskin |
| `10` | j_droll | `60` | j_todo_list | `110` | j_swashbuckler |
| `11` | j_sly | `61` | j_cavendish | `111` | j_troubadour |
| `12` | j_wily | `62` | j_card_sharp | `112` | j_certificate |
| `13` | j_clever | `63` | j_red_card | `113` | j_smeared |
| `14` | j_devious | `64` | j_madness | `114` | j_throwback |
| `15` | j_crafty | `65` | j_square | `115` | j_hanging_chad |
| `16` | j_half | `66` | j_seance | `116` | j_rough_gem |
| `17` | j_stencil | `67` | j_riff_raff | `117` | j_bloodstone |
| `18` | j_four_fingers | `68` | j_vampire | `118` | j_arrowhead |
| `19` | j_mime | `69` | j_shortcut | `119` | j_onyx_agate |
| `20` | j_credit_card | `70` | j_hologram | `120` | j_glass |
| `21` | j_ceremonial | `71` | j_vagabond | `121` | j_ring_master |
| `22` | j_banner | `72` | j_baron | `122` | j_flower_pot |
| `23` | j_mystic_summit | `73` | j_cloud_9 | `123` | j_blueprint |
| `24` | j_marble | `74` | j_rocket | `124` | j_wee |
| `25` | j_loyalty_card | `75` | j_obelisk | `125` | j_merry_andy |
| `26` | j_8_ball | `76` | j_midas_mask | `126` | j_oops |
| `27` | j_misprint | `77` | j_luchador | `127` | j_idol |
| `28` | j_dusk | `78` | j_photograph | `128` | j_seeing_double |
| `29` | j_raised_fist | `79` | j_gift | `129` | j_matador |
| `30` | j_chaos | `80` | j_turtle_bean | `130` | j_hit_the_road |
| `31` | j_fibonacci | `81` | j_erosion | `131` | j_duo |
| `32` | j_steel_joker | `82` | j_reserved_parking | `132` | j_trio |
| `33` | j_scary_face | `83` | j_mail | `133` | j_family |
| `34` | j_abstract | `84` | j_to_the_moon | `134` | j_order |
| `35` | j_delayed_grat | `85` | j_hallucination | `135` | j_tribe |
| `36` | j_hack | `86` | j_fortune_teller | `136` | j_stuntman |
| `37` | j_pareidolia | `87` | j_juggler | `137` | j_invisible |
| `38` | j_gros_michel | `88` | j_drunkard | `138` | j_brainstorm |
| `39` | j_even_steven | `89` | j_stone | `139` | j_satellite |
| `40` | j_odd_todd | `90` | j_golden | `140` | j_shoot_the_moon |
| `41` | j_scholar | `91` | j_lucky_cat | `141` | j_drivers_license |
| `42` | j_business | `92` | j_baseball | `142` | j_cartomancer |
| `43` | j_supernova | `93` | j_bull | `143` | j_astronomer |
| `44` | j_ride_the_bus | `94` | j_diet_cola | `144` | j_burnt |
| `45` | j_space | `95` | j_trading | `145` | j_bootstraps |
| `46` | j_egg | `96` | j_flash | `146` | j_caino |
| `47` | j_burglar | `97` | j_popcorn | `147` | j_triboulet |
| `48` | j_blackboard | `98` | j_trousers | `148` | j_yorick |
| `49` | j_runner | `99` | j_ancient | `149` | j_chicot |
| `50` | j_ice_cream | `100` | j_ramen | `150` | j_perkeo |
