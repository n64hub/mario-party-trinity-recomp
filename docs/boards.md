# Boards from other games, played in MP3

The combined program plays MP2's and MP1's boards as MP3 boards: MP3's party, items, characters and rules, on the
other game's map, spaces, paths, look and music, with the board's own events rebuilt as MP3 code. An MP1 board plays
as it did in MP1, with its own events and spaces, items being the one thing added: no bank is, nor a shop
unless the party asks for item shops (An MP1 board's item shops, below), and MP3's Boo, Bowser and Chance Time stay off
it: its own play, in MP1. All six of MP2's boards and all eight of MP1's are done; this is how they are put together.

Nothing of a ROM is in the repo. Everything of the guest board (its map, its models, its background, its music, its
text) is read from the guest game's ROM at run time.

## The pieces

| Where | What |
|---|---|
| `src/boards.cpp` | The program's side: maps the guest ROM into MP3's cartridge space, reads each board's data out of its overlay, answers the patches' natives. |
| `mp3-patches/boards.c` | MP3's side: the host board's setup replaced while a guest plays; the guest's spaces, paths, stars, Toads, Boos, bank, shop, models and own events. |
| `mp3-patches/board_select.c` | MP3's board select with a page for each game's boards, flipped with L and R. |

`tools/mp3_patches.sh` adds both patches to MP3's for the combined program only, as it does every `mp3-patches/*.c`.

### The host

A guest board runs in the overlay of one of MP3's boards, the host: Chilly Waters (board 0). Its `MB1_Create`,
`MB1_ObjectSetup` and `MB1_SaveInit` are patched. When `combined_board_guest()` says a guest is picked, they build the
guest's board in place of Chilly's. With no guest, Chilly plays as it always does. Chilly's own star code, Toad and
Boo routines are reused, at the guest's spaces.

### The guest ROMs

MP2's ROM sits in MP3's cartridge space at 0x02000000, after MP3's own, and MP1's at 0x04000000. MP3's own DMA, its
file system decoder and its background streaming then read a guest's files at its address plus that offset. Each guest
game is a `Guest` in `src/boards.cpp`: its ROM's place, its file system, its backgrounds', its message bank and its
board models' table. `combined_board_info` hands the patch the board's game's at their mapped addresses. A game whose
ROM isn't there has no boards to play; the other's still play.

### A board's entry

Each guest board is one `BoardEntry` in `src/boards.cpp`, holding offsets into that board's overlay in the guest ROM.
They are the same ones Party Planner 64 reads.

| Field | Meaning |
|---|---|
| `game` | Its game, `G_MP2` or `G_MP1`. |
| `overlay_rom`, `overlay_vram` | Where the board's overlay is in the ROM and where it runs. |
| `board_file`, `bg` | Its spaces' file (in its game's directory 10) and its background. |
| `map_bg` | Its whole-board picture, the Board view's (a background of its game's, the third number its board's setup passes as MP3's `MBObjectSetup` does), -1 none. |
| `table_refs` | The `lui`/`addiu` pairs where the overlay loads its event tables, up to four (MP1's boards have four). |
| `stars_at`, `toads_at`, `boos_at`, `banks_at`, `bank_coins_at`, `shops_at` | Its star, Toad, Boo, bank and shop space lists, with their counts. |
| `star_fn`, `boo_fn`, `bank_fn`, `shop_fn` | The overlay's routines for those events. They are known by address and replaced with MP3's own. |
| `music` | The board's song in its own game: MP2's music bank's index (its overlay's `HuAudSeqPlay`), MP1's song file's; 0xFFFF for none. |
| `gate_fns`, `gate_shut`, `gate_open` | Skeleton Key gates: the routine, the path the gate shuts, the path through it. |
| `star_places`, `toad_places` | A board's stars' spaces and their Toads' where its overlay keeps no list of them (`stars_at`, `toads_at` 0): Peach's Birthday Cake's one star and its Toad, Yoshi's Tropical Island's two stars (its Toads are listed). |

`read_events` walks the event tables and classifies each routine into a `GuestEvent`:

- `MERGE`: a path's end joining another, recognised by its 9-word shape (MP1's have it too).
- `SPLIT`: a fork, with its left and right path read from the routine (MP2's shape only; MP1's forks so far are each
  board's own).
- `STAR`, `BOO`, `BANK`, `SHOP`: by the routine addresses above.
- `GATE`: by `gate_fns`.
- `OWN`: anything else, the board's own event, with the routine's address in `fn`.

`combined_board_info` packs all of it into the patch's `GuestBoard`. The two structs' offsets have to match. Past the
events, at 0x64C, are the board's game (`GAME_MP2` 1, `GAME_MP1` 2), at 0x650 its ROM's place in MP3's cartridge space
and at 0x654 its board models' table.

### The natives

They are declared in the patch as `__asm__(".globl name\n name = 0x8F000Fxx")` and defined `extern "C"` in
`src/boards.cpp`.

| Address | Native |
|---|---|
| 0x8F000F40 | `combined_board_guest()`: board select's pick for a new party, 1-based, 0 for MP3's own. |
| 0x8F000F44 | `combined_board_info(GuestBoard*, guest)`: a guest board's data. |
| 0x8F000F48 | `combined_board_trace(what, a, b, c)`: a line on stderr under `COMBINED_BOARD_TRACE=1`. |
| 0x8F000F94 | `combined_slot_wrong(process, had, slot)`: a line on stderr, always, that a process's slot number was wrong (`mp3-patches/object_slots.c`). |
| 0x8F000F98 | `combined_board_costume(guest, chr)`: on guest board `guest` (0: the MP3 board being played) with costumes, the costume model a player wears there (Board costumes, below), as a file of MP2's, high or low by Character Models; 0 on any other board. |
| 0x8F000FA0 | `combined_board_fast()`: 1 when the Board Movement option is Fast, which walks MBMain at the pause menu's Fast whatever it says (an MP1 board's walk, What the patch does with it below). |
| 0x8F000FA8 | `recomp_model_leapt(slot)`: the engine's own (mario-party-engine's `src/model_ids.cpp`): a model put elsewhere at once, so no frame between the game's draws it on the way (the target of Wario's Battle Canyon's cannons, `wbc_target`). |
| 0x8F000F4C | `combined_board_slot(game, slot, text)`: board select's board of a guest game in a slot, its text and its guest number. |
| 0x8F000F50 | `combined_board_pick(guest)`: board select's pick. |
| 0x8F000F88 | `combined_board_picture(game, slot, dst)`: that board's picture, as an MP3 sprite file. |
| 0x8F000F7C | `combined_results_picture(frame, dst)`: the thumbnail of the guest board played on the end-of-game Results (`mp3-patches/results.c`), its board select picture in the frame of MP3's thumbnail at frame, as an MP3 sprite file. |
| 0x8F000FBC | `combined_board_name_picture(guest, dst)`: a guest board's name as file select's and the Party Mode hub's panels show a suspended party's (`mp3-patches/file_select.c`, `mp3-patches/hub_saved_games.c`, `docs/menus.md`), as an MP3 sprite file. |
| 0x8F000F54 | `combined_board_message(id, text)`: the board's game's message as MP3's window draws it; with 0x20000 MP1's, on any board. |
| 0x8F000FE8 | `combined_mp1_blocks(what)`: what MP1's blocks need on any board (MP1's party options, below): 0 the party's options and a test's bits, 1 where MP1's file system is mapped, 0 without its ROM, 2 whether the setup has the Bowser Bomb off, 3 whether it has an MP1 board's items off, 4 whether it has a guest board's Game Guy spaces on, 5 whether it has duels on any turn. |
| 0x8F000F24 | `combined_game_guy_picture(pixels, map)`: the guest's round green ? picture at pixels (32x32, RGBA32) with MP3's Game Guy in place of its ?, made the map view's 8x8 where map is set. The pictures are read from the player's ROMs. |
| 0x8F000F5C | `combined_board_sound(fx)`: MP3's sound effect that plays MP2's effect fx, or MP1's FX ID fx with 0x10000 set (0x10000 alone: 0 if MP1's are merged), -1 if it isn't merged. |
| 0x8F000F74 | `combined_boards_map()`: the guest ROMs mapped and their songs and effects merged, from MP3's boot as it sets up its sound driver (`func_80000EA8_main`), before the driver reads them. |

0x8F000F58 is the roulette's test (`mp3-patches/roulette.c`), and 0x8F000F60 `combined_bowser_space(player)`, MP2's
Bowser space played in MP2 (`src/combined.cpp`, beside Chance Time's 0x8F000F0C); 0x8F000F78 is `combined_mp1_options(set)`, the options the party's setup shows, MP1's and the Bowser Bomb, and which rows the board has (`mp3-patches/party_options.c`); 0x8F000F64 is `combined_mp1_scene(scene, player, changes, turns)`, one of MP1's own scenes played in MP1 from an MP1 board, or the Event Block's three from any (`src/combined.cpp`, A board's own scenes below); 0x8F000F70 is `combined_mp2_opening(changes)`, an MP2 board's party opening played in MP2 (The party's opening, below); 0x8F000F68 is
`combined_menu_colour(game, form)` and 0x8F000F6C `combined_logo_tab(kind, dst, look, detail)`, the menus' look
(`src/logos.cpp`, `docs/menus.md`); 0x8F000F90 is `combined_guest_ending(changes, bonus, turns)`, the party's end
played in the guest game (The party's end, below); 0x8F001004 is `combined_bank_scene(banked, changes, order)`, the
coins going into the coin bank there (The coin bank's scene, below); 0x8F000F9C is `combined_mp2_last5(changes, turns)`, an MP2
board's Last 5 Turns played in MP2 (Last 5 Turns, below). 0x8F000FA4 is `combined_item_coins(player)`, the coins an MP1 Item
minigame left the player, which the board, back, pays where it gives an Item minigame's item (`mp3-patches/items.c`). 0x8F000F80, 0x8F000F84,
0x8F000F8C, 0x8F000FAC, 0x8F000FB0 and 0x8F000FC4 are the Mini-Game Room's, 0x8F000FB4 and 0x8F000FB8 the guest boards' records' and
0x8F000FC0 the castle's Sound Room's, 0x8F000FC8, 0x8F000FCC, 0x8F000FD0, 0x8F000FD8, 0x8F000FEC, 0x8F000FF0, 0x8F000FF8,
0x8F000FFC, 0x8F001008, 0x8F00100C, 0x8F001010 and 0x8F001030 the coin bank's, 0x8F000FF4 the characters' colours' (`docs/characters.md`), and
0x8F000FD4 and 0x8F000FDC party setup's choice of minigames' (`docs/menus.md`). 0x8F000FE0 is the engine's
`recomp_hud_sprite_nudge` (`mp3-patches/minigame_toggles.c`). 0x8F001000 is `combined_rom_read(dst, src, size)`, the
sound driver's ROM read (`mp3-patches/end_music.c`; The party's end, below). 0x8F001034 is `combined_title_skipped()`,
whether the game opens without its title screen (`mp3-patches/title.c`).

## What the patch does with it

- **Spaces.** `MBMasuCreate` reads the guest's board file in place of the host's. Space types MP3 hasn't become blank
  ones (`guest_space_types`). MP3 places spaces at five times their file's coordinates and the board's scale
  (`MBBackMdlScaleGet`: 0.1 on MP3's boards, 0.1 over 1.2 on MP2's, 1.0 on MP1's), and so do the guests: MP2's loader
  (8005485C) at five times and its board's scale, MP1's (`LoadBoardSpaces`) at five times on a board drawn at 1.0. So a guest
  board's events use their game's distances and speeds as they are. MP1's board file has a longer
  header, made MP3's, and space types of its own: its Mini-Game spaces are MP3's Item spaces (where MP1's 1-player
  minigames play; without items, below, nothing else does), and its Mushroom spaces ? spaces that give MP3's Mushroom or Poison Mushroom item
  (`guest_mushroom`; without items they play MP1's own event, below), not counted for the ? space star; MP3's message for an item handed over calls it a very rare item,
  so there it says only which mushroom you got (`mushroom_line`). Its Chance Time and Bowser spaces are ? spaces too,
  marked with their MP1 kind (`guest_marks`): landing on one plays MP1's own Chance Time or Bowser space
  (`guest_mp1_space`, trace 27; A board's own scenes, below), and isn't counted for the ? space star but as a ! or
  Bowser space, as the results screen shows. On DK's, Wario's, Luigi's and Magma Mountain the Star places are MP1's too
  (`mp1_star_places_set`, DK's 0x2418D0): a blue space until the Star has been there, a Chance Time space after, all of
  them once it has been round. They are told from the party's saved order of places each time the board is set up, and
  the Event Block isn't hidden on one. On an MP2 board they are the blue spaces MP2's board files have there
  (`star_place_clear`, #627), all but the Star's own and Baby Bowser's: they pay coins and take a step to walk past, where
  a space of no kind takes none, and as in MP2 no hidden block is on one (`guest_blocks_set`, from the table each of
  MP2's boards has). On Peach's Birthday Cake, Yoshi's Tropical Island, Mario's Rainbow Castle and Eternal Star, where
  the Star doesn't travel, a Star place without one is blank.
- **A ? space that moves its lander** (`mp1_happening_end`, trace 127). MP3 and MP2 colour the player's panel by the
  space landed on, before its event. MP1 (its 80057B48) runs the event first, then colours the panel and pays by the
  space the player stands on by then. So on an MP1 board a ? space's panel stays uncoloured until its event is over, and
  a player it left on a blue space gets that space's 3 coins (6 in the last five turns) and a blue panel: past the end
  of the boulder's path on DK's Jungle Adventure (63), by the steam on Luigi's Engine Room (46, 47) and at the start's
  path on Eternal Star (10).
- **The spaces' look.** A guest board's spaces are drawn as its own game draws them, not by MP3's `MBMasuDraw` (its
  octagons): `guest_masu_draw`, which `MBMasuCreate` registers in its place, draws each space with its own game's
  picture (MP2's or MP1's round ones, read from that game's ROM, directory 0x0A) at its own size, even where the space
  means MP3's thing. The picture is by the space's type now, so a space MP3 changes mid-party (a ? space, the Star's)
  changes picture: MP2's types are MP3's; on an MP1 board a type is turned back to MP1's (an Item space is MP1's
  Mini-Game space) and a ? space marked a Mushroom, Chance Time or Bowser space (`guest_marks`) has that picture. A type
  the guest game has no picture for (MP3's bank or arrow on an MP1 board) keeps MP3's; an MP1 board's Battle space has
  MP2's, round as MP1's are, and a guest board's Game Guy space MP3's Game Guy on the guest's own round green one
  (`GAME_GUY_PIC`, `combined_game_guy_picture`). Both games draw a
  picture whole on a quad half as wide as MP3's, at their boards' scale times MP2's 2.0 or MP1's 1.0: an MP2 space is
  MP3's size, an MP1 one half of it. MP3's whole-board view (Board, Z at a turn's start) switches to the small set,
  the guest's own (MP2's and MP1's 8x8 ones). The pictures are freed with
  MP3's at the board's end (`func_800EA694_shared_board`). On an MP2 board Baby Bowser's Star space is drawn with
  MP2's black star (its picture 15, `guest_black_star`). MP2 gives that space the type 15, but here it stays of no
  kind (type 0), as 15 is MP3's Game Guy.
- **The landmark arrows.** An arrow space (type 13) points at its landmark: MP2's board setups turn each one there (its
  80054268), and so does `guest_arrows_set`, from a table of each arrow's space and its landmark's (trace 114), added
  in their spaces' order as MP3's `MBMasuArrowAngleAdd` wants them. An arrow never turned points straight up. Pirate
  Land has one, Space Land and Mystery Land three, Horror Land and Bowser Land two, Western Land none.
- **Background.** The guest's background, through MP3's own streaming. MP2's is HVQ-MPS, as MP3's, and is read where
  it is. MP1's tiles are HVQ 2.0, which MP3's decoder doesn't read, but MP3's board also takes a tile as a picture
  compressed its own way (a tag other than `HVQS`, a word, then MP3's slide compression of the 64x48 RGBA5551 pixels).
  So at start `mp1_backgrounds` (`src/boards.cpp`) decodes each tile of an MP1 board's background with MP1's own
  recompiled decoder (`func_8007FAC0`, `func_8007F54C`, which `tools/build.sh` exports as `mp1_func_...`, the names the
  Windows build gives them too), run on a memory of its own since its globals sit where MP3's code is, and writes them
  that way into a background directory after the guest ROMs: MP1's file 0, MP3's own HVQ-MPS tables, then the tiles.
  That decoder's hooks keep each tile's full colors as it goes, whether or not Background Colors is Full Color then, and
  a tile is known by its pixels, so MP3's code finds them for the tiles it draws (`tools/guest_settings.txt`).
- **Background animations.** MP2 animates a board's background by banks: other pictures of some of its tiles (Western
  Land's windmill, Pirate Land's sea, Space Land's lights...), a pack of them per board at 0x16EC470 of its ROM, which
  the board's start loads (MP2's 80053AA0) and a process steps through (its 800539A8): the next bank every 16 frames
  the camera stays still, then the picture's own tiles again. Western Land has two banks, Pirate, Horror, Space and
  Bowser Land one; Horror Land's is its night's picture's alone, and Mystery Land has none. MP3's tile streamer still
  has MP2's banks (`D_8010345C_shared_board` and on) but never sets one, and read a banked tile's map bytes, so
  lib/mario-party-3-recomp reads it from the bank's. `guest_banks_start` loads the guest's pack and runs MP2's stepper
  (`GuestBankMain`), only while the board's own picture is drawn: `MBBackLoad` and the scene's end put the map's tiles
  back. Its process has stat bit 0x80, as MP2's has (80053D98), so it goes on in the map view, where the others stop.
  MP2 also holds them where they are for some of its events (its 80053F7C, back with 80053F54), and so does
  `combined_banks_hold`: a Star's Toad or Baby Bowser passed (MP2's walk, 800650F0; `GuestStar`), the Warp Block
  (each board's item 2; `item_warp_block`), two players' duel (`MBKettouExec`), Space Land's beam (MP2's
  8010EA40) and Bowser Land's parade title (8011056C). Its UFO flight holds them too, but Mystery Land has none. Its
  map view (80067C6C) holds them: here the Board view draws another picture, which has none, so the board's comes
  back on the bank it was at, the frames to the next one kept. Its hidden blocks and its shaking screen hold none.
- **Board view picture.** MP3's Board view (`MBMapFullMain`) swaps the background for the one `MBObjectSetup` was
  given (Chilly Waters' 5, its whole-board picture), and its camera with it. On a guest board that slot points at the
  guest's own whole-board picture (`map_bg`, `GuestBoard`'s `mapBg`): MP2's are 8 (Western Land), 15, 22 (Horror Land
  by day; 23 at night), 29, 35 and 42, MP1's 4 (DK's Jungle Adventure), 14, 25, 36, 44, 53, 64 and 72, each its own
  board's setup's choice. An MP1 one is converted with its background, as the directory after it. MP1 draws its map
  picture see-through (alpha 150); here it is drawn whole, as MP3's and MP2's are. In a window wider than 4:3 the
  picture, the spaces and the marks on it are zoomed together, and the players' names are at the window's sides (Mario
  Party 3's `patches/widescreen.c`, `widescreen_map_view`, and its `src/game/map_view.cpp`).
- **Board view marks.** `MBMapFullMain` draws the marks of `D_80102708` over the picture, each a kind of MP3's own
  pictures (`D_801007A0`): MP3's Star is the Millennium Star, and Koopa, Bowser, banks and shops have none, as its
  boards' pictures show them. As a guest board's Board view loads its picture (`MBBackLoad`), `guest_map_marks` puts the
  guest game's own marks up in their place, by their files in the guest's ROM (`map_mark_files`; `DataRead`, patched
  here, reads them): Toad's head on the Star, Baby Bowser's on Eternal Star's Stars and at his place on an MP2 board,
  Boo, MP1's Koopa and Bowser, and MP2's Koopa Banks, Item Shops and Skeleton Key gates, and the glow over a Star's mark (`map_glow_files`). They are taken down as it
  loads the board's own background again. Traced (136: each mark's kind and its place on the screen).
- **Results picture.** MP3's Results after a minigame (`mgresultboard`), a Battle's (`mgresultbattle`) and Last 5
  Turns (`last5`) are drawn over a picture of the board's own, its background 4 on Chilly Waters (the next board's 7,
  and so on by three). On a guest board that slot points at the picture its own game's results after a minigame are
  drawn over (`results_bg`, `GuestBoard`'s `resultsBg`): MP2's overlay 0x70 takes the board's background + 2 (4, 12,
  18, 26, 32, 39), MP1's overlay 0x7C the table at 0x800C5270 (2, 9, 20, 30, 41, 49, 58, 71; func_8005049C loads
  it), not 0x40's, which is the end of the game's Results (6, 17, 26, 38, 46, 55, 67, 76). MP1 picks Peach's and
  Wario's by the chain the player is on; the slot holds the one the board's first chain gets. Each is a 320x240
  picture, 5x5 tiles, as MP3's is. An MP1 one is converted as its background and Board view picture are, into the
  directory after theirs.
- **Pause screen's logo.** MP3's board pause screen (`MBPauseTurnNumCreate`) shows the board's logo over the game's
  length and turn, read by board (Chilly Waters' 0x13/0x7D). On a guest board it shows its own game's logo of the board
  (`board_logo`, `GuestBoard`'s `logo`), read from that game's file system: MP2's 10/380 to 10/385 (its table at
  0x800CC640, Western Land to Bowser Land), MP1's 10/276 to 10/283 (51200.c's D_800C52D0, DK's Jungle Adventure to
  Eternal Star). Each is an ordinary sprite file, which MP3's loader takes as its own. MP1's are up to 88 high (MP3's
  50), so one taller than 74 is lifted to end at y 97, clear of the game length's box below.
- **Camera clip.** MP2's backgrounds look from about five times as far as MP3's. At that distance a term of the board
  camera's projection overflows a matrix's 16.16, and every model in that camera draws nowhere. `guest_clip_set`
  halves the near distance, after every background MP3 loads (`MBBackLoad`): a load resets the clip.
- **Board scale.** MP3 draws its board models at the background's scale (`MBBackMdlScaleGet`): 0.1 on MP3's boards,
  1.0 on MP1's, whose world is ten times as big. On MP2's it is 0.1 over 1.2: MP2's background loader (its 80050B20,
  at 80050C58) divides a background's eye and scale by 1.2 when the eye, at five times its file's, stands 5000 or
  higher, which every MP2 board's background and its alternate view do (their results, duel and event pictures don't).
  MP3's `MBBackCreate` has no such step, so `func_800E6FBC_shared_board`, which it calls between the five times and
  setting the camera, does it on an MP2 board. Without it an MP2 board was 1.2 times as big while MP2's speeds stayed
  as they were, and every event that moves at a speed took 1.2 times as long (Mystery Land's UFO 204 frames, MP2's
  170). That is right for models on the board, but MP3's guide
  Toad (`MBGuideCreate`: the party's opening, the Star's map) is a board model in a camera of its own, made for 0.1. On
  a guest board its camera (`MBGuideCameraCreate`) stands back by the board's scale over 0.1. A model of MP3's put in a
  camera other than the board's needs the same. Sizes and distances MP3 wrote as numbers for 0.1 are ten times too
  small on MP1's boards too: `combined_board_scale()` (10 on MP1's, 1 on MP3's own, 1 over 1.2 on MP2's) multiplies them, in
  `mp3-patches/board_scale.c`: the dice block's size and height over the player, the hop that hits it, players sharing
  a space standing apart (`MBPlayerPosFixSet`, which tells who shares one by the space, as two paths can have the same), a fork's arrows, the point the board camera looks at
  (`MBCameraPos3DSet`), the coins number over a player (`MBCoinChangeCreate`) and the height of the Toad who pops up
  over the player as an Item space's minigame is called and of Tumble over the camera's point as the round's is (the
  ITEM GAME book's process `func_800E0C94` and `MBMgCallExec`), and the minigame's category over that book
  (`MBTelopMgTypeCreate`: 56 over the camera's point; on an MP1 board it says 1-PLAYER GAME for an Item space's, which
  is MP1's Mini-Game space there), the item space's Toad or Baby Bowser, his light and the item's
  ball (`func_800F7FE8`, `func_800F76A4`: 50 and 25 over the player) and the duel's Goomba (`MBKettouExec`,
  `MBBattleKuriboStart`: 30 over the player), whose calls the battle space's routine
  (`func_800FB624`) is patched to make too, in place of its own copies. The Magic Lamp and the Lucky Lamp
  (`MB1Ev_ItemMajinLamp`, `MB1Ev_ItemStarYoke`: down from 100 to 30 over the player, their smoke, and the Lucky Lamp's
  star, which flies at the camera and takes the Star away) are sized there too, and so are the Barter Box, the Plunder
  Chest, the Lucky Charm's coin and Game Guy, by their models' numbers as a board model is drawn
  (`func_800D93C0_shared_board`), and the Poison or Reverse Mushroom circling the player it was given
  (`func_80116904`, `func_80116758`). A player's own height is not a model's number, so the two events that lift one are
  patched to scale it: Game Guy flying off with the player (`MB1Ev_ItemGambleCoin`) and the Warp Block's swap
  (`MBItemWarpBlockSwap`), which MP1's own warp uses too. The Toad, the Goomba and the lamps bob at a height of their own, which MP3 has
  at 0, as its spaces are; on an MP1 board it is the player's, its spaces standing at their own heights. A new piece
  of MP3's on a guest board with a number for a size or distance multiplies it the same way. Time is the other thing MP3 fixed for its own
  boards: it takes every step in the walk speed option's 5, 10 or 15 frames, its spaces being about evenly apart, where
  MP1 walks at 19 a frame and its long steps (DK's bridges) take longer. On an MP1 board a walking step
  (`MBPlayerPosMoveSet`) takes its length over 19 frames, scaled by the option as MP3 scales its own (frames over 10);
  a jump to a space the board marks as one (0x8000, as MP1's walk does at 0x8005CB1C) is MP1's: as high (180) and in
  its 20 frames, scaled by the option as MP3's 15, where MP3's, a tenth of its height there, slid the player through
  a pipe's side (#228). A jump past players in the way is MP3's, ten times as high, but MP1 never jumps past players,
  and one longer than MP1's walk there would take is walked in MP1's time, on the ground: with players on the space
  before DK's plank, the next to go flew across it in a jump of 15 frames (#226). The option is the speed MBMain walks
  at: the pause menu's, but Fast under the Board Movement option's Fast (`combined_board_fast`), which walks MBMain in
  5 frames whatever the pause menu says; read from the pause menu alone, at its Normal those 5 matched no MP1 step and
  every step took MP3's 5 frames, DK's plank as fast as any other (#226).
  The step itself is walked by MP3's own patch of the function (its `board_walk.c`, here `mp3_MBPlayerPosMoveSet`),
  which moves the player on every frame: the game's mover stands still for each step's last one (#991).
- **Pinned to the screen's middle.** MP3 puts the roll and the steps left over the player at (160, 120 - 24 times the
  zoom), as its camera stands on the player. Near a map's edge `MBBackPosClamp` holds the camera back (sooner in a wider
  window, which would show past the map) and the player walks off the middle, so in `mp3-patches/board_scale.c` the
  number moves by as much as the camera is held back (`number_place`), which is nothing anywhere else (#807). An item
  shown over the player is a sprite at (160, 90) for the same reason: one a shop sells, its Item Bag and what is knocked
  out of it, a hidden block's. MP3's `item_over_player` (its `patches/dice_number.c`, called by hooks in its `us.toml`)
  moves each by `player_edge_shift`, which is weak there and which `board_scale.c` replaces for MP1's scale (#956).
- **The party's opening.** MP3's (overlay `opboard`: the Millennium Star's welcome and the dice for the turn order,
  over the host's background and badge, which it loads by the board's number) gives way to the guest game's own,
  played in that game while MP3's screen stays black, as its scenes are (A board's own scenes, below): MP1's overlay
  0x62 (the board's logo, Koopa's welcome, the dice) or MP2's 0x55 (the land's story, the dice), which MP2's 0x3D
  plays after the board's event 1 has set its players up, as a new party of MP2's does. Start skips MP2's logo
  and flight over the map, on to the land's story and the dice, from the first party on: MP2 takes it only with the
  board's flag of having been played to its results set (5 + the board, set by its results, 0x51), so the trip sets it
  (`mp2_goto_hook`, #951). MP3's skip has no such condition. MP1's opening has none in MP1:
  here Start cuts its logo and its flight over the map, on to the players coming out of the pipe and Koopa's welcome
  (`mp1-patches/opening.c`, #951). Any human's Start does it, on all eight boards. The patched process
  (`func_80108B3C_opboard`, `mp3-patches/boards.c`) calls `combined_guest_opening` (`mp3-patches/chance_time.c`).
  The guest's dice move its players' whole structs into the turn order; `guest_turn_order` (`src/combined.cpp`) says
  whose each is by their characters, and the patch swaps MP3's `GwPlayer` entries the same way. MP3 gives its own 10
  starting coins (both guests' openings give them too, in their own game, and they aren't taken over). Where the guest isn't there to
  play it, MP3's own opening plays. MP3's screen stays closed from the scene before (its own opening, which opens it,
  never runs), so opboard's watcher (`func_80108C0C_opboard`, patched) leaves for the board without its star-grid wipe
  out: a wipe out starts from an open screen, and showed the board without its players at full brightness first.
- **Last 5 Turns.** At the end of the round five turns before the last, MP3's board calls its `last5` (overlay 0x51,
  event 0, stat 0x192: the Millennium Star's or Bowser's scene and a player's 10 coins) with its screen black, and goes
  on to the next round when it returns. MP2's board calls its own at the same point: overlay 0x40, the land's Toad in
  his costume (Baby Bowser in Bowser Land) on the land's own stage, and a guest (Koopa, Whomp, or Bowser in Bowser
  Land) who picks a winner and gives that player a 10-coin present (Bowser one of those last). On an MP2 board that
  one plays in MP3's place, in MP2, as its scenes are: the patched setup (`func_801059A0_last5`,
  `mp3-patches/last5.c`) calls `combined_mp2_last5` (`src/combined.cpp`), which plays it as a trip (`Kind::Scene`,
  id `mp2::LAST5`) with the players, coins and Stars, the board and the turns. It reads nothing else (no flags, not
  whose turn), gives the coins in `gPlayers` itself and leaves by `omOvlReturnEx(1)`, where the trip ends; the coins
  come back as the changes (s16[8]) and the patch gives them by `MBPlayerCoinAdd`, then returns to the board as
  MP3's own does. Where MP2 is not there, or with `COMBINED_MP3_LAST5=1` (for a before-and-after), MP3's own plays.
  MP1's board has its own at the same point too: overlay 0x3F, where Koopa Troopa comes out on the board's stage, reads
  the standings, says who he thinks will win and what the last turns are worth, and nobody gets anything. (Eternal Star
  has no Koopa at a start, so his last words there leave out its bonus.) On an MP1 board that one or MP3's plays, one as
  likely as the other (`docs/decisions.md`, 129; #906). The patch rolls for it with the party's own dice (`rand8`), on
  an MP1 board only, so every player online sees the same one, and plays MP1's as a trip like its other scenes
  (`combined_mp1_scene`, `mp1::LAST5`). Its song stands in the board song's place, so the patch stops the held one after
  it, as MP3's own does, and the board starts its song over. `COMBINED_MP1_LAST5=1` always plays MP1's and `=0` always
  MP3's; the log says which it was ("Last 5 Turns on an MP1 board").
  In MP3's own scene the one who joins the host (Bowser, or the guest of the other show) waits at x 750, just past
  4:3's right side, and runs back there at the end. MP3's `us.toml` moves that spot out with the window
  (`func_801073B0_last5`) and lengthens his runs to match, so a wide window shows him neither before nor after (#920).
- **The party's end.** After the last turn MP3 goes to `boardresult` (overlay 0x4F: its Bonus Stars and "YOU ARE
  THE WINNER") and from it to the Results board (0x55). On a guest board the guest game's own end plays in its place,
  in that game, up to the fade after its Superstar, and MP3's Results follow it. The patched setup
  (`func_801059A0_boardresult`, `mp3-patches/boards.c`) calls `combined_guest_ending` (`src/combined.cpp`), which
  plays it as a trip of its own (`Kind::Ending`) with the players' Stars, coins and Bonus counts (MP3's minigame
  coins, most coins held and ? spaces landed on are the guest's counts of the same) and the turns: MP2's overlay 0x52
  (its Bonus Stars, with flag 0x4E set when MP3's Bonus is on), then where it goes on to (the land's story and its
  Superstar, `mp2_goto_hook` following each goto), left at its goto to its results, 0x51; MP1's 0x42 (its Bonus
  Stars) and then 0x41 (its Superstar), left at its goto to 0x64, or 0x41 alone with the Bonus off, and with nobody
  holding a Star, where MP1 plays 0x43 and no Superstar, MP3's own end. 0x41 takes its places from 0x42 (0x800ED154,
  s16[4], first to fourth), so with the Bonus off `mp1_goto_hook` fills them, by the Results' rule below: left at the
  board's zeros, player 1 was the Superstar and last too, whoever won, and the scene crashed (`func_800A0D50`). Neither
  game has added its Bonus Stars to its players' Stars when it leaves (its own results do that), so `combined_guest_ending` counts them as the guest
  showed them, each to every player with the most of its count where that is above 0, and to nobody where all four
  have the most (both games' rule: "all four players are Mini-Game Stars, so no Stars will be awarded"),
  and they come back as the changes (s16[8]: the coins, then the Stars). The Results board shows its rows by a
  table of each place's player (0x800CC378, s16[4], first to fourth), which boardresult's Superstar scene fills: the
  patch fills it in the guest's end's place, by Stars and then coins, a tie to the lower player number. A Daisy or
  Waluigi player is named by their own name in the guest's text (the Bonus Stars' awards, the Superstar), as the
  names the guest's text draws (MP2's pictures, MP1's messages) are made theirs (`docs/characters.md`).
  The guest's end song plays on under MP3's Results from where it was, as in the guest's own (#569): `merge_music` adds
  the songs the ends leave on (`end_songs`): MP2's 0x10, MP1's Superstar's (3 with the title's sound set, so of its
  second song file) and 0x40, on which MP1's end without a Star (0x43) leaves. `mp3_music::end_music` (`src/combined.cpp`)
  starts MP3's copy on parked MP3 as the guest starts its own, unheard, and before each of the guest's audio tasks makes
  MP3's frames of it up to the guest's place (the sequence's ticks and the time since) and two past it. At the switch
  those are queued and MP3's own next frame follows on. The patch still asks for the song as it goes to 0x55, which
  plays none of its own (trace 99 with 4): nothing starts over where it plays already. To load a song on a parked MP3,
  its sound driver's ROM read (`func_80000FE4_main`) doesn't wait for the PI's message, which only the running game gets
  (`mp3-patches/end_music.c`). `COMBINED_AUDIO_TRACE` prints both places. MP2's first-clear story ending (0x61) and MP1's (0x63) are not played.
  boardresult closes the saved party on its way out (`func_8010BAD8_boardresult`: the party's flags cleared, the board
  and its winner's character counted as played, the save written), so the patch does the same (`party_over`): without
  it the mode select's cannon still led back into the party that had ended. `COMBINED_MP3_ENDING=1` plays
  MP3's own end on every board, for a comparison.
- **Paths.** `MERGE` and `SPLIT` become MP3 events (`GuestMerge`, `GuestFork`). A computer player's fork choice takes
  the shorter way to the star, except where the guest has a rule of its own: at MP1's own forks (DK's gates, Luigi's
  Engine Room's two, Magma Mountain's roulettes, Mario's castle's two) it is MP1's decision tree for that fork, read from
  MP1's ROM (`mp1_fork`, `mp1_fork_pick`, trace 116), which looks at where the Star is, the steps left, the coins, the
  rank and the turns left. The spaces to the Star (`distance`) are counted through the boards' own forks too, by the ways open now,
  and by a shut door's or gate's only where nothing else leads there: it had stopped at those forks, so both ways were
  as far and the computers mostly took the same one: on DK's board Bowser's, and at Mario's castle never the way up (#848).
  They go on where a space sends a player (`sent_next`: Wario's cannons, Luigi's pipes, the way down from the top of
  Mario's castle), and along the paths a walk goes along only (`walk_from`): DK's boulder's holds most of another's
  spaces but not 127, a Star's place on it, which had looked out of reach. A place only a ? space's event reaches
  (Luigi's steam's path, Mystery Land's other zones) counts as out of reach.
- **A computer player's items.** MP3 decides them by Chilly Waters' trees, which tell how near a player is to the Star by that
  board's space numbers, so on a guest board they meant nothing. `combined_item_leaf` (trace 117) gives the same rules
  and chances by the spaces left on the guest's board: near is the last 6 before the Star, a Golden Mushroom is
  for 7 to 25 with 20 coins in hand. It has the Golden, Poison and Reverse Mushrooms, the Warp Block, the Magic
  Lamp and the Lucky Lamp; the other items' trees don't ask where anybody is, and stay MP3's.
  A path that ends with no way on (no event at its last space), on a space partway along another path, goes on along
  that path (`guest_path_joins`, a join added before the events are made, trace 108): the game walks such a path past
  its end, into whatever is read there (MP2's leftover memory, here space 0), and put a player across the board.
  Space Land's first path is the one: Start, then the road's 10 and 21, now on to the road's 32 (path 1's fifth).
  Western Land's track paths, each ending on the next one's first space, are not joined.
- **Stars, Toads, Boos, bank, shop.** These use Chilly's routines at the guest's spaces, but for an MP1 board's Star,
  which is MP1's own scene (`mp1_star_scene`, A board's own scenes, below). Its second Boo is made by
  `guest_boo2_create`. An MP1 board's Boos are MP1's own: passing its Boo place plays MP1's Boo (`GuestMp1Boo`, A board's
  own scenes, below), not MP3's (`guest_mp3_boo`), and MP3's Boo Bell rings MP1's Boo there (`GuestMp1BooBell`, the
  item's hook: MP1's Boo scene for the player who rang it, trace 49), or nothing on a board with no Boo
  (`MBItemNullExec`). The Star's place shows the board's own game's Toad where MP3's shows the Millennium Star
  (`MB1_StarGuideCreate`, `guest_toad`): MP2's 0x17 on an MP2 board, MP1's 0x3A on an MP1 board, each at its own
  game's size and standing in place as in its game, where MP3's star bobs (MP2's in his own idle motion, below). The
  Toad is turned to the board camera and tilted back towards it, as MP1's and MP2's boards make him (`guest_toad_face`,
  MP3's `func_800ECC54_shared_board`, which is MP1's `func_8004CDCC` and MP2's `func_80056754`; on an MP2 board Baby
  Bowser and the fake Toad too), so his face shows under the high camera: upright, only his cap showed and MP2's looked
  squashed (issue 81). The next Star's show after a purchase
  (`MB1Ev_StarGuideIn`, MP3's guide pointing at the Star's new place) has that Toad grow in at the new place, in the
  light MP3's star appears in. On an MP2 board the show is MP2's own, by the board's own MP2 guide, not MP3's
  Tumble (MP2's Star show, below). On an MP2 board Boo (`MB1_TeresaGuideCreate`) is MP2's 0x8, one model where MP3's is
  two, which its fades (`teresa_alpha`) allow for, and his event (`mp2_boo_event`, from `GuestBoo`) is MP3's menus and
  steal at the board's own Boo with MP2's coming and going: Boo fades in at his place with MP2's sound, turns to the
  player and the camera goes to him; at the end he fades out and the camera comes back. Chilly's `MB1Ev_Teresa` can't
  play there: it finds its Boo by the space on the player's path, so on a guest board it made a Boo off camera. The bank and the shop are the board's own buildings.
- **MP1's Star show** (`MB1Ev_StarMapView`, `mp1_star_show`): on an MP1 board the show of where the Star is, at the
  party's first Star and after each purchase that moves it, is MP1's (`func_800F6CD8` on DK's Jungle Adventure, the same
  on its other boards), where MP3's Tumble said MP3's lines (issue 478). MP1's guide Toad (its model 0x5D) stands in
  MP3's guide corner and camera, upright as MP1 has him, at 1.0 (MP1's 0.5 from a camera half as far off), and hops in
  with his motion 0x70003. He says page 1 with his voice (0x465); the camera goes to the Star's place at 5.0, where the
  board's own Toad stands through the whole show; the Star (0x40) comes out 500 over him with 0x6D, sparkling
  (`mp1_show_frames`: MP1's 0x6B, one a frame, each out 16), and 30 frames later goes down onto him with 0x44, spinning
  20 degrees and shrinking 0.02 a frame; page 2 is said meanwhile. The pages are 0x4E8 and 0x4E9 of the party's first
  Star, 0x4EA and 0x4EB of a next one, and 0x4E6 and 0x4E7 on the boards whose Star stays (`mp1_star_stays`). Without
  MP1's guide model the show is MP3's. Traced (120).
- **Eternal Star's show** (`es_star_show`) is its own, as in MP1 (its `func_800F6BD8`; issue 905): no one place to go
  to, so a Baby Bowser (model 0x7B, his one motion 0xA00E8, which he laughs in) stands in the guide's corner over the
  board and says that the seven Baby Bowsers are placed, each with a Star (0x4EE and 0x4EF), with his announcement's
  sound (0xF0). It plays at the party's start and again when the seventh Star is won and all seven are back (0x4F0 and
  0x4F1, and those from then on): MP1's `func_8004D8A4`, as that Star is given, sends the board to it straight from the
  keeper's scene, and so does `EsStar` (`guest_scene_play` leaves the board closed for it, as after a Toad's Star that
  moves). That all seven were won once is `ES_AGAIN`, bit 2 of `boardData`'s byte 14, saved with the party. Traced (120).
- **The Star show's song** is the board's game's: MP1's 0x2B (Eternal Star's own show's, 0x30), MP2's 0x11 (`star_songs`, merged with the boards' songs;
  `GuestBoard`'s `starSong`), MP3's 0x12 without them (trace 99, its last number 5).
- **MP2's Star show** (`MB1Ev_StarMapView`, `mp2_star_show`, `mp2_guides`): on an MP2 board the Star's show, at the
  party's first Star and after each purchase, is MP2's (its boards' `func_80102FFC`, the same on all six), by the
  board's own MP2 guide in MP3's guide corner and camera (issue 186): Toad in the board's dress, or Baby Bowser on
  Bowser Land, MP2's model for the board (MP2's `MBGuideCreate`, 0x80050304, and its table at 0x800CC0E0) at MP2's 1.43,
  upright (only MP3's `MBGuideCreate`, 0x800E5DD4, leans its guide, 15 degrees to the camera; with that lean he was
  tilted to his side on the two boards that turn him), turned by MP2's angle (0x800CC6C4: 30 degrees on Pirate and
  Horror Land) with his head turned back by it, so that he looks at the player (`mp2_guide_head`: MP2's 0x8005B338,
  which turns off the head's own turns in his motion and sets the part `c100_1-atama` to -30; issue 573), with his
  motion (0x800CC6A8's) from his hop in on (MP2's `func_80102F4C` ends by starting it; MP3's hop, `func_80106544`,
  starts none, so the show does) and again at each place. He says one message of MP2's in three pages, the party's first
  Star's, the next one's, or the one with the fake Toad out (0x6AF, 0x6B0 and 0x6B1; Baby Bowser's 0x6B2, 0x6B3 and
  0x6B4), with his word as he starts (Toad's 0x11E, Baby Bowser's 0x363). Page 1; the camera to the Star's place and its
  Toad grows in (`MB1Ev_StarGuideIn`); page 2; the camera to Baby Bowser's place (or, with the fake Toad out, MP2's
  random order between the Star's and the fake's), his motion quicker (MP2's 0x80029FE4, the model's 0x44: 5, 5, 2, 2, 3
  and 2 by board) and Toad's face the second one; page 3. Toad's faces are MP2's files 0x80039 and 0x8003A on his face
  texture (MP2's `MBGuideFaceCreate(guide, 2, 8, face)`, its name `c160n_0_DEF`), loaded from MP2's files by
  `mp2_guide_face` as MP3's `func_80017790_main` and `func_80017AD8_main` load MP3's; Baby Bowser has none. With the fake Toad out MP2
  grows no Toad in (both stand on its board already); here the Star's Toad grows in all the same, as the show is a scene
  of its own whose Toad at the Star is the one `MB1Ev_StarGuideIn` makes.
- **MP2's Skeleton Key gates** (`guest_gates_make`, `guest_gate_models`): MP2's gate code, shared by its six boards
  with tables by the board, makes the board's gate model at each gate's place, the second a link of the first, facing
  along its path, its motion paused at its first frame: shut. The gate event (`GuestGate`) opens it as the key is
  spent, its motion played forward with MP2's sound, and the player passing its place shuts it behind them, played
  back (`GuestGatePass`, MP2's own event at the place), as MP3's Chilly Waters' gates do. The places: Western Land 148
  and 149, Pirate Land 93 and 94, Horror Land 130 and 131, Space Land 121 and 122, Mystery Land 101 and 82, Bowser Land
  113 and 114.
- **MP2's depth-only models.** Some of MP2's board models draw nothing but their depth, hiding what passes behind or
  below them: Pirate Land's water plane (0x7D) where Sushi surfaces, Bowser Land's pipes' (0x8C, 0x8D) and the
  parade's at the castle's door and its last pipe (0x8E, 0x8F). MP2 sets their attribute 0x80000 as it makes them,
  MP3's `func_8001C258_main` (Woody Woods' own does it); without it they draw as grey shapes.
- **MP2's models' own motions.** MP2 starts a board model's built-in motion as it makes it, with `func_80043DAC`,
  which is MP3's `MBModelTempAllocFree`, the same routine; `guest_model` calls it for the models MP2 starts it for
  (`mp2_moving`, `guest_moving`): Toad 0x17, 0x18, the coin piles 0x6C, Western Land's train 0x74 and 0x75, Bowser
  Land's parade floats (0x7B and the lineup's 0x91-0x9B) and its signs 0x90, Space Land's Snifit 0x84, police car 0x85
  and beam 0x88, Pirate Land's Thwomp 0xB, 0xA4, the boards' Skeleton Key gates (0x73, 0x7C, 0x80 to 0x83), and the fake
  Toad's Baby Bowser 0x1D and his smoke 0x6. MP2 starts
  none for its Boo 0x8, which its events move by hand. The list is read from MP2's recompiled code: every
  `func_80043DAC` that follows a model's creation, the model's number the argument of that creation.
  MP1 does the same with its `func_8003E174` (the same routine again); `guest_moving` has it for the MP1 models in
  `mp1_moving`, so far Yoshi's Tropical Island's two Yoshis (0x72, 0x73) and its whirlpools (0x75), and Eternal
  Star's keepers (0x79).
  A motion that runs can still show nothing: MP3, as MP2, passes over a motion's track whose half-word at 4 (from the
  file) is negative, and MP1 never looks at it. Two of MP1's models have it so in all their tracks, Peach's Piranha
  Plant (0xA00A6) and the Warp Block (0xA0001), so `mp1_motion_whole` clears it on MP1's models as they are made (#496).
- **An MP1 board's figures** (`mp1_figures`), the ones every MP1 board's own setup makes, each MP1's model where MP1
  puts it, unturned as MP1 leaves them: Koopa with his flag at the start (0x39; not on Eternal Star), MP1's Boo at each Boo place (0x6A, its `boos_at` spaces, 0.6 the size, 0.8 on Yoshi's island, and marked on
  the map as MP3's Boo is), and Bowser at his place on DK's (space 112), Peach's (67) and Luigi's
  (72) boards. MP1 leaves that Bowser out under its flag 0xD, which nothing in a party sets. The other boards' Bowser
  is drawn with their own events (Yoshi's, Wario's, Magma Mountain's, Eternal Star's); Rainbow Castle's is the
  castle top's.
- **Bowser's walk** (`bomb_go_off`) goes on from a path's end only by that space's event, so each board's own fork
  must give the fifth player (`GwSystem.current_player_index` 4) a way: an event that stands aside for him there ends
  his walk with steps left. Any other junction he takes at random. MP1's and MP3's events don't know a fifth player,
  so on their boards `combined_bowser_way` gives him his way, asked at every space he walks on from: on an MP1 board
  one of its own fork's ways at random (`guest_fork_ways`), never one only paying or a key opens while there is another
  (`guest_barred_way`), and where its event sends a player elsewhere (Eternal Star's warps and Bowser, Wario's cannons,
  Luigi's pipes, the castle's top) he is put down there, with none of the event's words, tolls or changes to the board;
  on MP3's own a table read from each board's events (`bowser_ways`): the gates, where he turns back as a player
  without a key, Deep Bloober Sea's machine, Creepy Cavern's Whomps, Waluigi's Island's ways back to the start, its
  detonators (which don't blow up under him) and its jump. A walk ends after 100 spaces and four for each step whatever
  he meets. He is paid nothing: MP1's Koopa and Bowser visits leave him alone, and his three dice never come up all
  alike. MP3 keeps four of the coin numbers shown over a player's head, and a fifth's end writes over player 1's, which
  crashed the board as it closed for the round's minigame, so `MBCoinChangeCreate` makes one for the four players only.
- **Baby Bowser.** The Bowser Bomb's Bowser (`mp3-patches/bowser_bomb.c`) walks from Baby Bowser's space, which
  `combined_baby_bowser_space()` gives for every MP2 board alike. MP1's and MP3's boards have no Baby Bowser: there
  Bowser comes out by himself at one of the board's own Bowser spaces, at random, one with nobody on it if there is one
  (`combined_bowser_start`), and an MP1 board's own Bowser (its model 0x3B, `mp1_bowser`) is hidden until he is gone
  again (`combined_board_bowser_show`). What hands the Bomb out is MP2's on every board: its Item minigames (and Bowser
  Land's shop). MP2 keeps Baby Bowser at one of Toad's places and moves him to Toad's last place each time a Star is
  bought, so his space is the Star space of the Star before the current one in the party's order (the order's last at
  the party's first Star). He stands there (`baby_bowser_stand`), MP2's model 0x1D at that Star's Toad place in his
  own motion, as MP2's board setup makes him (its `func_80105DDC`, which every MP2 board calls, at Toad's place
  `0x800F93C4`). A Star bought moves him with the Stars (`stars_rebuild`); he isn't there while a fake Toad stands at
  his place, and once the fake's smoke has turned into him he stays. A Bomb's Bowser hides him while Bowser is out
  (`combined_board_bowser_show`), as MP2's Bowser comes out of him. The Board view (Z before a roll) marks him there
  with MP2's own icon (file 0xA00AD, its mark 0xB), but while the fake Toad is out, who has a Star's mark (Board view
  marks, above). Traced (36: his place, its Toad space, 1).
  A player passing his place is stopped there (`baby_bowser_event`, from `GuestStar`), as by Western Land's
  `func_80108E0C` (every MP2 board's alike): the camera on him, then with no coins his "You ruined my fun!" (0x422);
  else he says who he is (0x421), hops twice (MP2's `func_80059120`, 2.0 up and -0.5 a frame, MP3's
  `func_800EE688_shared_board`), and by the player's place (Stars, then coins) gives 5 coins instead 2, 5, 15 or 20
  times in 100 for 1st to 4th (his table `801122A4`, 0x424); else takes 5 coins (0x423), or all a player with fewer
  has (0x425). What he takes is his pile (MP2's `800F8D18`, here boardData's halfword 2, which MP1's boards use for
  their Koopa): a player in the Bowser Suit is given it (0x426), or 20 coins while it is empty (0x427). Traced (103:
  his place, the roll or -1, then 0 nothing, 1 gave, 2 took, 3 the Bowser Suit's).
- **Gates.** `GuestGate` opens with a Skeleton Key.
- **A reversed walk** (a Reverse Mushroom's, which no guest board hands out for now, decision 142: `guest_reverse_walk`, from `MBMasuEventCall`). MP3 walks a reversed
  player back along a path by its places on it, and leaves turning where a path begins to Chilly Waters' own reverse
  events at its joins and forks; its start sends a player on to the space past it either way. A guest's paths have only
  their forward events, so a reversed walk went on past a path's first space into what lies before its list (from
  Pirate Land's start, across the board and into the sea) and kept that place as the next turn's way on. Now each step's
  next space, set as the player goes on from a space (event 8) and as they arrive (1), is one a forward walk comes to
  this space from: on the walk's first step the one they came from, as MP3's; then the place before on the path, or
  each place whose way across is this space (a path's last space's MERGE, GATE or SPLIT, or a board's own fork's ways
  from its space, `guest_fork_ways`), each space once, but not the space just left, nor a place no forward walk comes
  to (a party's start, only ever left, and its path up to where a join leads into it, `guest_paths_entered`: on DK's
  Jungle Adventure the loop joins the start's path at 81, so a walk comes back from the Whomps' paths to their fork at
  116 and on to 81, not to the start; nor a board's list of spaces no walk goes along, as Magma Mountain's two of
  nearly all its spaces), nor into another path a forward walk could only take now by paying, with a key or not at
  all (a gate's open way, a Thwomp's or a Whomp's guarded one, the Flower Lottery's winner's way, a Magma Mountain
  shortcut, a door's way while shut or the way past it while open: `guest_barred_way`), across or where it ends on this
  space (the Flower Lottery's way ends back on its fork at 81, so a walk there goes back to 8, not into it), nor back
  out of one the player is not on (Luigi's Engine Room's door at 107 leads to 99 past the way round by 24: shut, a walk
  back from 99 that came round by 24 goes back to 24 only), nor through a shut door from behind, on the walk's first
  step too (its doors turn over behind a player who came through one: `luigi_shut_between` has the step each of the
  eleven stands across). A board's own send (Eternal Star's warps and Bowser's visit, Wario's cannons and Fly Guy, Luigi's pipes and steam,
  Rainbow Castle's top, Bowser Land's warps) is no step: a walk comes back to the space it puts a player down on (`guest_paths_sent`) and turns forward
  there, as at a start: in Luigi's Engine Room from the red space at 32 to 42, the pipes' end at 98, and on to 42. Each
  path whose first spaces no walk comes to is traced at the board's start (127: the path, how many, its length). Two
  are the player's choice, asked as a fork's are (`guest_choose_way`) as they go on. As on MP3's boards the choice is
  any way but the one they came from: at a fork its other forward ways as well, but those barred now
  (`guest_ways_forward`), and the way taken says whether the walk goes on backward or forward; once turned forward, a
  join they come to asks too, back along its other way or on (`guest_reverse_join`). More than two (Space Land's hub at
  120, where paths 9, 14 and 18 end and four begin) are asked with MP3's arrows, one toward each, as the hub asks going
  forward
  (`guest_choose_arrows`), a computer taking the one nearest the Star at a fork's chance (`guest_reverse_cpu`); none, at a start or just past a shut door, turns the walk
  round onto the way forward, and it is a forward walk from there (`rev`'s bit 0 off, as MP3's own starts leave it), its forks,
  joins and doors a forward walk's: from Pirate Land's start (114) the ship's 113, then 0, 83, 82, and from 15 in Luigi's
  Engine Room with the blue doors shut 31, 64, 33. Where the walk ends, the space's way forward is left as its back, which MP3's end of a reversed walk swaps into the next turn's way on: a walk ended on 0 just past the start goes on to 11, not back to the ship. The forward
  joins', forks' and gates' events stand aside while a player walks backward (`guest_reverse_skip`), and so do each
  board's own forks' (`guest_fork_event`): Pirate Land's and Yoshi's Tropical Island's Thwomps, DK's and Horror Land's
  Whomps and DK's gates, the Flower Lottery, Luigi's doors and fork, Magma Mountain's roulettes, Space Land's hub,
  Eternal Star's forks, and the fork after Bowser Land's first Parade Planning Office (its office still asks). A
  board's other events passed (a toll, an offer, a Whomp or Thwomp stepping behind the player) happen both ways, as
  MP3's own pass events do. Traced (107).
- **Items a board can't use** are left out of its prizes (`mp3-patches/items.c`, from the mask
  `combined_item_mask` gives): the Koopa Kard where it has no bank, the Cellular Shopper where it has no shop of its own, the
  Skeleton Key where it has no gate a key opens, the Lamps where its Star doesn't move, and the Reverse Mushroom on
  every guest board for now (decision 142; one in a hand of a party saved earlier is made a Mushroom, `hands_fix`). At each setup the board
  overlay's tables are changed: the Item space's boxes (Toad's, Baby Bowser's) and their outcomes that give Skeleton
  Keys alone (Toad's Mushrooms and Baby Bowser's Warp Blocks instead, #913), the computer's skipped Item minigame,
  the hidden Item Block and the shops' Item Bag; an item left out has its place taken by the next one the board can use.
  A shop's stock loses the item, and its menu, one of MP3's messages with the items and prices written in it, loses
  that line as it is shown (`combined_shop_menu`), so the row chosen is the row bought (#571). MP3's own six Item
  minigames play for five prizes that the instructions before them draw from one of two lists of eight (at `0x800A11D0`,
  also with the instructions off): an item left out has its place in the list, and its chances, taken by one of the other
  list's (`inst_prizes_fix`, #913). MP2's Item minigames' prize sets are changed the same way before one plays
  (`src/combined.cpp`'s `item_sets`, from `combined_boards_item_mask`), and a prize the board can't use, should one
  come, is another as the board gives it. MP3's own boards hand out all of MP3's items; none of MP3's tables has the Bomb, on any board.
- **Hidden blocks** are the board's own game's (`guest_blocks_set`). An MP2 board has MP3's coin and Star blocks, which
  are MP2's two (20 coins, a Star), hidden only while Bonus is on, as MP3 hides them; not MP3's Item block. An MP1
  board has none of MP3's: it has MP1's Event Block (below), which the others have beside their own where the party
  turned it on.
- **MP1's party options.** A party has MP1's options (`MP1_OPTIONS`): the Event Block and the Speed, Slow, Warp, Plus
  and Minus blocks. On an MP1 board they are all on until the player turns one off; on MP2's and MP3's boards, whose
  own games haven't them, all off until the player turns one on (decision 80). An
  MP1 board has the item shops and battle spaces as two more, off until the player turns them on, and its items, on
  until the player turns them off (below). MP1's No Koopa and No Boo are left out
  (decision 37): Koopa and Boo are always there. They are rows on the party's setup's Party Options
  page (`docs/menus.md`); `COMBINED_MP1_OPTIONS` sets them for a test. Story Mode and the Duel maps have none, and
  so has every party without MP1's ROM.
  The rows keep the last party's, over a restart too (`party_options.txt`, `src/party_options.cpp`; decision 122), MP1
  boards' apart from the others'; an online match has the host's on every PC, so the players' boards are the same.
- **The Bowser Bomb off.** The Party Options page's Items tab, on every board of the three games, turns the Bomb off for the party
  (decision 87), on until the player turns it off. Off, nothing hands one out: `combined_boards_item_mask` has it among
  the items MP2's Item minigames leave out, on MP3's own boards too, and Bowser Land's Item Shop rolls again. The party
  keeps it as `NO_BOMB` in byte 17 (State a board keeps, below). The Appearing Act's Bowser is that space's own, not a
  Bomb, and walks either way. Story Mode and the Duel maps have no such row, and a party without MP2's ROM,
  whose minigames hand the Bomb out, has it grey. The rows keep it, and an online match has the host's, as MP1's options.
  They are kept in the party's `boardData`: on a guest board in byte 8, from `MB1_SaveInit`, with the Event Block's
  space in half word 3; on MP3's own boards, which use those for things of their own, in byte 14, from the party's
  first turn (`mp1_turn_start`), with the Event Block's space in half word 6. Byte 14's 0x80 says they were kept, so a
  party saved before they were there goes on without. The blocks' models, pictures and words are read from MP1's ROM
  on every board (`mp1_block_file`, `mp1_say`). What they do, from MP1's own code:
  - The **Event Block** (`mp1_event_block_land`) is hidden on a blue or red space at random (never one that hides an
    MP3 block), at a turn's start where it isn't yet, and found when a player lands there, after the space's own event. It is MP1's Event Block model (MP1's data 0xA0003), hit as Western
    Land's direction block is (MP3's hidden block where MP1's file can't be read), and what it gave is shown over it,
    MP1's picture of Koopa, Boo or Bowser's shell (0xA000F, 0xA000E and 0xA0010), as MP1's text says it. Each of its three is MP1's own scene, played in MP1 (A board's own scenes, below): Koopa gives 20
    coins (MP1's overlay 0x60); Boo steals coins or a Star (0x65, as at a Boo place); Bowser takes 20 coins, all of them
    where fewer, and nothing at none (0x45). Each is a 1 in 3, and the block then hides again on another space. Without
    MP1 there to play them, Koopa's and Bowser's are played on the board with MP1's words, and Boo is a stand-in that
    steals up to 10 coins from a rival at random (MP3's Boo event moves the board's Boo, which an MP1 board hasn't).
  - **Dice blocks.** A turn's plain roll is one of the blocks the party has, a 1 in 32 chance each, as in MP1, where they are
    blocks that come at random, not dice a player picks. The roll is patched in (`func_800DBC2C_shared_board`, EE660.c),
    and what the block does is done after the roll and before the walk (`MBMasuEventCall`'s activation 9,
    `mp1_block_after`). Speed rolls 8 to 10 and Slow 1 to 3; Plus gives as many coins as the roll and Minus takes as
    many; Warp swaps the player with another at random on another space (MP3's Warp Block's swap), and the player
    doesn't move after it: MP3 sets the current space as a player walks, so `MBMasuEventCall` leaves the space the Warp
    put them on as the current one, and what is there is what plays (#564). With nobody on another space a Warp is a plain roll. The block is chosen as it is made,
    once a turn (`mp1_block_choose`; a party without any draws no random number for it, and the dice a board's event
    rolls, or the turn order's, are never one), so the player sees which it is before the hit: `func_800DC128_shared_board`
    (EE660.c) is patched to make MP1's own block (`mp1_block_model`), MP1's model (data 0xA0000, the Warp's 0xA0001)
    with its kind's animated faces (0xA0004 plain, then Plus, Minus, Speed and Slow), turning as MP1's do (plain, Plus
    and Minus), and the Warp's own motion. Each appears with its own sound, as in MP1 (`mp1_block_sound`): MP3 has the
    Warp's (0x10F), Speed's (0x110) and Slow's (0x111), and Plus's and Minus's are MP1's 0x7D and 0x7E. A die's roll
    (MP3's 0x100, a loop) plays as each hangs over the player but the Warp, which MP1 leaves silent and gives its own
    sound at the hit (0x10D): MP3 does both for its own Warp Block, so MP1's has that one's kind (`unk_0A` 5, #966). A plain die is MP1's on an MP1 board, and MP3's on the others. MP1's blocks are MP3's size and height there (`board_scale.c`); MP3's own
    hidden blocks on a guest board are made at the board's scale's height too (`block_create`).
- **An MP1 board's item shops** (decision 25), while the party's Item Shop option is on (`MP1_ITEM_SHOP`, 0x40): MP3's
  shops, two on DK's Jungle Adventure, Wario's Battle Canyon and Luigi's Engine Room and one on the others, at
  `mp1_shops`' places (`src/boards.cpp`): each a space of the board's with no event of its own, where a player passes
  the shop, and the place behind it where the shop's pad lies, over 64 of the board's units from each star's Toad, as
  the grown pad reaches about that far to each side (#759). The board's file has no space there, so `MBMasuCreate` makes
  one past the board's own (`guest_shops_set`), and the board has shops (`shops`, `shopMasu`) only with the option on:
  its SHOP events are left out without it, and the Cellular Shopper out of its prizes. A blue octagonal pad comes up
  at each as a player reaches it, and is hidden the rest of the time (#879; `mp1_shop_pads`, trace 121: the shops, whether each pad was made), not MP3's mushroom house, which hid the
  board behind it (#845). It is that house's own floor: the house's file is read with its two halves left off, its
  colour is its material's, set as it is drawn (`shop_pad_set`), and the file's own light colours are made white, as
  they left no blue in it. The Board view marks it with MP2's Item Shop mark, the red shell, as MP1 has none. The space it is passed at has the white chest of MP2's Item space over
  its own picture (`guest_shop_marks_draw`), at three quarters of its size, so it still shows the blue space it is, and
  in the map view too. The chest is cut out of its green as the picture is read from MP2's ROM (`green_mark_cut`), so
  without that ROM there is none. A player passing gets the
  whole of MP3's shop, not MP2's way of it below (`mp1_shop_visit`), kept by Toad, or Baby Bowser a third of
  the time, rolled as MP3 rolls it. The pad grows from nothing to its full size and turns the keeper's colour, orange for Toad and
  purple for Baby Bowser; as it is all but grown the keeper spins in on it in a flash of light, with the sound of a warp,
  and greets as MP3's does. `MB1Ev_ShopMasu` then sells, with MP3's lines and map: as on an MP2 board it finds none of
  Chilly's shop spaces on the path, so it makes no house or keeper of its own. After it the keeper spins out, the pad
  turns blue and shrinks away, and the steps left are shown again. The keeper is two thirds of MP3's size, about
  Mario's height (`SHOP_KEEPER_SIZE`): at MP3's he towered over the players there (issue 571). The others on the space
  step aside for as long as the shop plays (`mp1_shop_aside`), to the shopper's sides and across from the shop: behind
  the space, where `MBPlayerPosFixSet` puts them, is where the keeper comes out (#806). A walk that ends on the shop's
  space gets the shop, then the space's own effect, and so does a player MP1's Warp Block puts there, whose turn ends on
  it (`mp1_warp_shop`, #770); the one they swapped with gets neither, as it isn't their turn. Traced 35, as an MP2
  board's.
- **An MP1 board without items** (decision 127), while the party's Enable Mario Party 1 items is off. The party keeps
  it as `NO_ITEMS` (0x20) in byte 17 (State a board keeps, below), so a party saved before it was there has its items.
  `guest_space_types` marks the board's Mini-Game spaces (`MP1_MINI_GAME`), and they stay MP3's Item spaces to look at
  and to count for the Item bonus. A landing there goes to `guest_mini_game` in place of MP3's Item space event
  (`MBPlayerMasuColorSet`, which MP3 calls just before it picks the event, hands it to the ? space's): no Toad or Baby
  Bowser with boxes, no "your hands are full" and no last turn without a minigame, straight to the roulette, which draws
  from MP1's 1-player minigames alone (`MBMgCallListCreate`'s patch), of those the party has chosen, or all of them
  where it has chosen none. With the computer players' minigames skipped, one of theirs is decided by a roll at their
  level, for 10 coins. The shops are left out in `mp1_options`, whatever the row says, so the Cellular Shopper is too.
  Traced 135: the space, the player, 0 played, or skipped with 1 lost and 2 won.
  Its Mushroom spaces play MP1's own event (`mp1_mushroom_event`, after its func_8005727C's case 8): MP1's Mushroom Block
  over the player, its top turning between the two mushrooms (MP1's pictures and times, whatever the block holds, which
  is rolled as it is hit), its "Block" prompt, and A to hit it (a computer at once). Two times in three it is a Mushroom, and
  the player rolls again at once; one in three a Poisonous Mushroom, and they miss their next turn, told so by MP1's
  message as it comes (`mp1_poisoned_turn`, at the turn's start). Both leave the turn's usual way by `turn_go_on`, which
  begins MBMain's loop anew at the roll or at the turn's end, as MP3 does when the board comes back from a minigame.
  Traced 137: the space, the player, 1 for the poisonous one; 138 a turn missed: the space, the player, who misses
  theirs still (a bit each).
- **An MP1 board's battle spaces** (decision 37), while the party's Battle Spaces option is on (`MP1_BATTLE_SPACES`,
  0x80): three or four of the board's own Mini-Game and Mushroom spaces, `mp1_battles` in `src/boards.cpp`, picked by
  hand to be spread around the board and to leave it more than half of each kind. `guest_space_types` makes them MP3's
  Battle spaces as the board loads (trace 122: the space), so a landing plays MP3's battle (`func_800FB624`): the
  Goomba, the stake, the pot and a Battle minigame of any of the three games. With the option off no space is changed.
  A scene MP1 plays draws the board itself, so `mp1-patches/battle_spaces.c` puts them, with MP2's picture, on that one
  too.
- **A guest board's Game Guy spaces** (decision 137), while the party's Game Guy Spaces option is on (`GUEST_GAME_GUY`):
  one of an MP1 board's blue spaces and two of an MP2 board's, `game_guys` in `src/boards.cpp`, picked by hand: a plain
  blue space with no event, shop or battle space on it and no Star's place beside it, and the two of an MP2 board far
  apart. `guest_space_types` makes them MP3's type 15 as the board loads (trace 139: the space), so a landing plays MP3's
  own Game Guy event (10C230.c): he takes every coin, one of his minigames follows, and the board comes back with what
  was won. He is drawn smaller than MP3 has him (`model_size`, `mp3-patches/board_scale.c`), for the Lucky Charm too: at
  0.85 of his size on an MP2 board and 0.5 on an MP1 board, whose spaces are small beside its players (decision 140). A
  player without coins is sent off as on MP3's boards. A computer plays his minigame out on the screen as a person does,
  whatever the pause menu says of the computers' minigames (140): where they are skipped, MP3 rolls its result out of
  sight, up to 64 times its coins, and a hook of MBMain's (`mp3-patches/hooks.toml`) passes that by on a guest board. The
  Lucky Charm still goes by the pause menu, as MP3's boards do. In MP1's own scenes `mp1-patches/battle_spaces.c` puts
  the space on the board too, as a type of its own (`SPACE_TYPE_GAME_GUY`), asking 0x8F000F28, `combined_game_guy_space`,
  which one it is (-1 none).
- **Duels on any turn** (decision 137), while the party's Same-Space Duels option is on. MP3 looks for a duel after a
  landing only in the last five turns (`MBKettouPlayerBitGet`); `same_space_duels` lifts that, and everything after it is
  as it was: the lander picks the opponent where there are more, and the wager. It works on a guest board
  (`GUEST_DUELS`) and on MP3's own (`OWN_DUELS`).
- **Models.** The guest's own models load by its game's data number. `func_8000B108_main` is patched so that a number
  with `GUEST_DATA` (0x40000000) set is read from the guest's file system. `guest_model(index)` reads the game's board
  model table (MP2's `func_80043510`'s, MP1's `MBModelCreate`'s) for a board piece.
  An MP3 board model's `rot` is the way it faces, not angles: MP3's model update draws only its yaw,
  `MBVecAngleGet(&rot)` from x and z (0 along +z, 90 along +x), so writing `rot.y`, as MP1 and MP2 turn theirs, or
  adding to `rot.x` turns nothing. `guest_face(o, yaw)` faces a model to an MP1 or MP2 yaw in degrees, and
  `face_to(o, place)` to a place (`MBVecDirGet(&o->coords, place, &o->rot)`: `MBVecDirGet(a, b)` is the way from a to b,
  and the other order turns the model's back to the place); a turn steps the yaw with `guest_face` (`wbc_happening`).
- **Music.** The board plays its own game's song. As MP3 boots, `merge_music` (`src/boards.cpp`) adds the guest
  boards' songs to MP3's music bank (MBF0), with the instrument banks they play on appended to MP3's bank file: MP2's
  are read from its own MBF0, MP1's from its song file (S2 at ROM 0x15396A0, 81 songs, each with its bank). The three
  games' songs and banks are of one kind (libaudio's compressed MIDI and `ALBankFile`), so they play in MP3's sound
  driver as they are; the songs' MIDI and the waves stay in the guest's ROM and are read from there as they play.
  `guest_songs` maps a board to its song's new index, which `MB1_Create` plays (0x18 when a guest has none; trace 99:
  the song and what `HuAudSeqPlay` returned, then 0). A song a board's event plays besides its own is added too
  (`event_songs`, its new index in `guest_event_songs`, the event's `eventSong`): Bowser Land's parade plays MP2's
  parade song (0x3E) from the line that it starts (0x503) to its last (0x504 or 0x505), and the board's song again after (trace 99 with 1
  and 2). Horror Land has one song, day and night, in MP2 too: its overlay plays 0xB as it starts and no other song
  when the time turns (the night version with a theremin is Mario Party Superstars' remake).
  Under MP1's own scenes (A board's own scenes, below) only MP1 runs, so MP3's song goes on there as MP3's own sound
  made on its parked RDRAM: `mp3_music` (`src/combined.cpp`), on from the switch to MP1 to the switch back,
  has each of MP1's audio tasks first run MP3's audio manager's frame (its DMA buffers aged, `func_80008BAC`;
  `n_alAudioFrame`, `func_8006BA3C`; its microcode, `n_aspMain`) into a place of combined.cpp's own in MP3's RDRAM
  (0x80FF0000 to 0x80FFFFFF: the command list, the samples, a stack), the runtime's calls by address and PI reads on
  that thread MP3's (`recomp::slots::set_thread_slot`). MP1's audio queue mixes the samples in
  (`ultramodern::slots::set_audio_mix`), from MP3's rate to MP1's, at MP1's music volume (0x800CDB00, of 127, squared
  as the audio library plays it): the scenes take it from 127 to 96 over their first half second, 4.9 dB down, and
  MP1's board, which isn't there to, brings it back up over its own first half second after (`func_800420A0`), so
  `mp3_music::bring_back` does on MP3's. The original measures the same: a passage of DK's Jungle Adventure's song is
  4.6 to 5.0 dB lower in Boo's and Toad's scenes than on the board.
  The song goes on across both switches without a gap: at the switch (`recomp::slots::set_switch_hook`, both games
  still and no RSP task running) `mp3_music::enter` takes the frame MP3 had made and not queued, makes the ones after
  it and queues two at once, since MP3 keeps little more than one queued and MP1's first comes later than that;
  `mp3_music::leave` queues what is made and not yet played, and MP3's own next frame follows on from it (the frame it
  parked with is not queued a second time). A scene's own song (0x800C5996 not below 0: Bowser's) holds MP3's where it is from
  when it starts to the scene's end, not only while it plays: MP1 plays one song at a time, so its board's song is gone
  once Bowser's has played, and the rest of his visit (his exit, the castle's turn and its drumroll on Mario's Rainbow
  Castle) is silent but for its sounds. His scene fades his song out as he leaves (`func_800601D4`, 40 frames), which
  marks no song at once, and MP3's came back there, under the turn, 2 s before the scene's end. As MP3's song is
  first held it is also stopped (`finish_song`: its music manager's stop, `func_800035E8`), and its last notes, which
  ring on for up to a second, are made and dropped with MP1's next audio tasks: stopped only by the board after the
  scene, they rang as its picture came back, until the song started over. (Not under the bank's scene, whose end starts
  no song over.) Then the board's song starts over as the board comes back from it (`combined_mp1_scene`'s 0x4000, `guest_scene_play`'s
  stop, `func_8004A950_main`, and `HuAudSeqPlay`, which does nothing for the song playing already; trace 99 with 3), as MP1's board starts its song over after Bowser's; after a scene with none of its
  own (Boo's, Koopa's) it goes on from where it was, as in MP1. `mp1_goto_hook` stops MP1's music as MP1 parks
  (`mp1_silence`; Guests' sounds as they park, below), and as a scene starts if MP1 still marks a song (one left marked
  by a minigame held MP3's song silent for the whole of the next scene, the castle's turn or a Boo's, and then started
  it over), so only a scene's own song holds MP3's. MP1's sounds stop as MP1 parks at a scene's end too, but nothing
  there is cut short: the castle's drumroll (sound 0xE4) has died away by then, its last hit some 40 dB down, as
  in MP1; what sounded cut was the board's song, back under the roll, stopping with it. The board's opening (`BOARD_INTRO`, 0x62) is left as it was: MP1 plays it before its board starts its song.
- **Guests' sounds as they park.** MP1's and MP2's main loops stop the song and every sound effect as they change
  overlays (MP1 at 0x8005E730: `func_80060198`, `func_8006073C`; MP2 at 0x800779C8: `func_80079464`, `func_80011128` for
  song players 0 and 1, `func_80079868`). A guest parks in the change's `omOvlGotoEx`, before its loop gets there, and
  its sound with it, so a sound still playing at the end of a scene or a minigame was held, and heard for a moment as
  the guest's next minigame or scene began. `mp1_silence` and `mp2_silence` (`src/combined.cpp`) make those calls as
  the guest parks. The stop is only asked for then: the frame already made, the voices' release and the reverb's echo
  still wait in the parked game, and were a blip with an echo as its next rules screen came up, and MP3's song for
  50 ms after a scene that had played its own (Bowser's). So the game switched to is silent for its first six buffers
  (100 ms) with its reverb emptied (`sound_join::settle`), unless its sound went on without a stop (`mp3_music`, above, and the party's end's song).
  `COMBINED_AUDIO_TRACE` prints the level of each of its first buffers.
- **When the banks are merged.** MP3's sound driver reads its music bank's header and table, its bank file and its
  effects' sections once, as it starts at boot (`func_800007FC_main`), and plays no song past the count it read then
  (`HuAudSeqPlay` returns -1). So the guest ROMs are mapped and merged (`combined_boards_map_roms`) from the patch of
  `func_80000EA8_main`, which copies the driver's settings just before boot starts it, not at MP3's first frame. The
  merged banks don't fit the driver's heap MP3 gives it (512 KB at 0x802E0000, 0x2BD0 bytes free with MP3's own banks;
  MP1's and MP2's instrument banks add about 104 KB), so the patch of `func_80077250_main` (libaudio's `alHeapInit`,
  called only by the driver's start) moves it to 1 MB at 0x80400000: MP3, a 4 MB game, never uses RDRAM past
  0x80400000, and each game's slot swaps its own 16 MB. About 135 KB of it is free with all the merges in.
- **Sound effects.** MP3 plays effects from one bank. As MP3 boots, `merge_sfx` (`src/boards.cpp`) adds to it the
  MP2 effects listed in `board_sounds` and after them the castle's Sound Room's (`src/music_room.cpp`), with only the scripts they run and the sounds those name; the waves are read
  from MP2's ROM as they play. The bank's effect and sound sections are read into MP3's audio heap at boot. The merge
  stays within `SFX_ROOM` (128 KB: over twice the 0xD893 bytes MP2's and MP1's lists take with the Sound Room's, which
  the ~135 KB free counts; it was 0x2000 when the heap had 0x2BD0 bytes free) and
  leaves MP3's bank alone, with a line on stderr, if the lists would take more. An event plays
  MP2's effect with `guest_sound(fx)`, MP2's own number; a number that isn't listed plays nothing and says so on
  stderr. Each board adds the effects its events play to `board_sounds`. Western Land's are 0x0C and 0x0D (the
  direction block's forward and back) and 0x399 (the engine's puff of smoke). Pirate Land's are 0x36D and 0x36E (a Thwomp rises and sinks), 0x3AA and 0x3AB (a cannon fires and hits) and 0x3AD (Sushi's splash). Bowser Land's are 0x408 (a pipe, in and out), 0x404 (an office's sign turning), and the parade's fanfare and its title's fireworks (0x40F, 0x409). Mystery Land's are 0x3EE (a warp), 0x3F4 (the UFO's beam) and 0x3EF (the UFO stopping over the player, before the alien speaks). Horror Land's are 0x3D1 and 0x3D2 (daybreak and nightfall, with MP2's word of it: `hl_turn`, so at a ? space, the round's end, the dance and the Darkness Lamp), 0xEA (a Whomp's voice by day), 0x3D3, 0x3E1 and 0x3DD (Mr. I appearing, lifting the player off, going), 0x379 (the lamp lit) and 0x3E2 (the ghosts' dance, after the ghosts' 0xEB as they come out). MP2's Horror Land code has three more routines with sounds of its own (0x3D4 to 0x3D7, 0x3E8, 0x3EA, at 0x801158C0, 0x8011A7B4 and 0x8011AAE8) that nothing in its overlay calls or lists, so none of its events plays them. Every MP2 board's are the voices of its Toad, Koopas and Boo (0x120, 0xE6, 0xEB) and Multiplying Toads' (0x11E the fake's offer, 0x332 Bowser's word, 0x36C the fake's smoke), and its players' cries and jumps in MP2's six characters' voices (0xFC to 0x101, 0x111 to 0x116, 0x103 to 0x108 and 0x42 to 0x47: Players' voices, below).
- **MP1's sound effects.** MP1 has no SBF0 bank: its driver plays an FX ID from its FX table ('T3' at ROM
  0x01832AE0), whose entry names a sound, its rate and either a pan and volume or a script of its own byte code (MP1's
  ops, each with a 16-bit wait). `merge_sfx` makes each ID in `mp1_board_sounds`, and the Sound Room's after them, one more MP3 effect after MP2's, in the same
  bank and room: it plays the ID's script through as MP1's driver would, and writes what that does as MP3's script
  ops (sound, rate, pan, volume, reverb, note on, pitch, release, waits), MP1's loops unrolled and repeats folded back
  into MP3's loop op, a script that never ends (DK's boulder's roll, a gate's move) as MP3's jump back to its wait, and
  each child voice MP1's script starts as a layer of its own, starting after its wait. MP1's pitch curve (0xA4, with
  its scale 0xA5 and stop 0xA6: a table of steps, one a frame, added to the script's pitch, func_80010148) has no MP3
  op, so it is played out frame by frame as pitch changes (0x9A), a held voice's frames until the curve comes back to
  where it was looped with the jump: Lakitu's ride's warble (0xE5, 1500 cents down and up twice a second) and the
  boulder's roll (0x8B). MP1's other sways (0x88, 0x89, 0x9A, 0xA2, 0xA3) are left out; of the effects merged,
  only Magma Mountain's eruption has any. The sounds the scripts name are added as MP2's are, their waves read from MP1's ROM as they
  play. An event plays one with `mp1_sound(fx)`, MP1's own FX ID; `mp1_sound_or(fx, mp3)` plays MP3's mp3 instead
  without MP1's, and `mp3_sound(mp3)` plays MP3's only then, where MP1's event plays nothing. A layer may take any
  of a pool of the driver's voices, as MP3's own do (0x150 the first, 0x2A0 the second), so two effects at once don't
  cut each other. The two that loop, 0x8B and 0x92, play till their event stops them (`mp1_sound_stop(handle, fx)`,
  which also stops a further layer whose first voice another sound has taken; HuAudFXStop alone leaves it playing) and
  are a priority above the rest, so no short sound takes their voices. The boards' are:
  - every MP1 board: 0x432, the on-board Koopa's voice as he gives coins where MP1's own scene doesn't play, and 0x45F
    to 0x464, a player's hurt cry, Mario's to DK's (`mp1_cry`, as MP1's func_80060618 picks it: 0x45F plus the character;
    Waluigi and Daisy, who have none there, cry as `guest_voice`'s 0x111);
  - DK's Jungle Adventure: 0x8F, a Whomp's voice to a player without the coins; 0x8B, the boulder's roll, stopped
    for its last bound with 0x8D as it leaves the ground and lands; 0x92 as a gate moves and 0x93 as it stops; each of the
    boulder's runners cries out (`mp1_cry`);
  - Wario's Battle Canyon: at a cannon, 0xCB (a second firing's word), 0xC4, 0xC5 and 0xC2 as the player jumps up,
    drops and lands in the barrel, 0xBE and 0xC6 for the shot and the flight (Bowser's cannon too); the target's hops
    0xC1 and its stop 0xC8; nothing as a player shot there lands, as in MP1; 0xCF as the Fly Guy brings a player down
    on Bowser's plateau;
  - Luigi's Engine Room: 0xD5 and 0xD6 as the doors move and stop, 0xDA at a door switch without the coins, 0xD4
    into the pipe and out, 0xDF for the steam. Nobody cries out on it: MP1 plays 0x45E there, whose
    entry in its sound table has volume 0;
  - Mario's Rainbow Castle: 0xE5, Lakitu's ride down;
  - Bowser's Magma Mountain: 0xE8 and 0xEE (the eruption and Bowser's voice) as the eruption opens, and 0xEB, 0xEC
    and 0xED in turn, one for each fireball;
  - Eternal Star: 0x47, the smoke a warp (and Bowser's send) leaves and arrives in, and at a ? space; 0x4D, Bowser's
    laugh before he sends the player off.
  - every board, MP3's and MP2's too: 0x7D and 0x7E as a Plus or a Minus Block appears (Dice blocks, above);
  - every board's Star show (MP1's Star show, above): Toad's 0x465, and 0x6D and 0x44 as the Star comes out and goes
    down; Eternal Star's: its Baby Bowser's 0xF0.
  Not rebuilt, so not merged, are the space sounds Eternal Star's overlay plays by a space's type as
  it moves a player over spaces (0x2F to 0x61, at 0x800F9CEC and 0x800F9F40), no event's. Peach's
  Birthday Cake's and Yoshi's Tropical Island's overlays play only the Koopa's 0x432 and the star show's. MP1's own scenes (its Koopa, Boo and Bowser, a door switch paid for)
  play in MP1, with its sounds.
- **Players' voices.** Where MP2's event has a player cry out, MP2 plays a line in that player's voice (its
  `0x800797DC`: the line's Mario sound plus the character), which MP3 has in every character's voice too, Daisy's and
  Waluigi's included. `guest_voice(line, player)` plays MP2's own sound for MP2's six characters, the line plus the
  character, merged with the boards' effects (`board_sounds`: 0xFC to 0x101, its "Oh no!", 0x111 to 0x116, a hurt
  cry, 0x103 to 0x108, a cheer, and 0x42 to 0x47, the jump), as MP2 and its minigames do. Waluigi and Daisy, who have
  no MP2 voice, play MP3's nearest line in their own (`CharFXPlay`'s number, the line plus the character plus 1):
  0x111 as 0x286 and 0x103 as 0x2BD, as `src/combined.cpp`'s `guest_voices` pairs, and 0xFC as the short cry 0x286,
  since MP3 has no "Oh no!" (its 0x26B, which the minigames' stand-ins play for it, is "I lost!"). MP2's 0x42 is no
  voice but the character's jump, which MP2 plays as a player leaves the ground; theirs is MP3's 0x3A, which MP3's
  board walk plays with its jump. Without MP2's sounds every player gets MP3's. Western Land's train's hit
  players cry 0x111 as it reaches them, and 0xFC as they land on the start; a station's rider jumps (0x42) onto the
  car and off it; at the Hootenanny everyone cheers (0x103, MP3's joy motion), then the one who paid cries 0xFC with
  its sad one, as in MP2. Pirate Land's ride jumps (0x42) onto Sushi and off; a cannon's hit players cry 0x111 and land
  on the start with 0xFC. Horror Land's Mr. I lifts the player off with 0x111. Space Land's beam's hit players cry
  0xFC and its police car's riders 0x111 as it picks them up (they get off without a word, as in MP2); Mystery Land's
  cursed player cries 0xFC as the curse lands (MP2's shrine has no voice of its own, and its cursed player's turn says
  only its line); Bowser Land's parade runners 0x111 as they start and 0xFC as they stop. MP2's other calls in these overlays are its Bowser Bomb's
  (`mp3-patches/bowser_bomb.c` plays MP3's own voice there) and routines nothing calls (Western Land's 0x80113C18,
  Pirate Land's 0x80112360, Horror Land's 0x801158C0). Trace 77: MP2's line, the player, and the effect
  played: MP2's sound's number in MP3's bank (past MP3's own effects, `combined_board_sound`'s) or MP3's line's.
- **Board costumes.** On Western, Pirate, Space, Mystery and Horror Land, MP2 dresses its six characters for the
  board (Bowser Land has none): a cowboy's, a pirate's, a space suit, an explorer's, a wizard's. The party's
  opening plays in MP2 and shows them, but the players' pieces are MP3's own (`MBPlayerModelCreate`, the shared
  board's 105D50.c), which made each character's MP3 model, so they changed back once play began (issue #214). The
  patched `MBPlayerModelCreate` asks `combined_board_costume` for the costume: each MP2 character's dir has five
  pairs, low then high, 0xD4/0xD5 to 0xDC/0xDD, in MP2's board order (Western, Pirate, Horror, Space, Mystery), the dir
  read from MP2's character table (ROM 0xCE038, 0x18 bytes a character, the dir at 4). The piece is made from that
  file (`MBModelFileCreate`, GUEST_DATA and COSTUME_DATA) with MP3's shadow and scale for the character, and plays MP3's motions, as
  MP2's costumes share its characters' skeletons. Character Models picks the pair's high or low model as the piece is
  made. The Bowser Suit's piece keeps MP3's. With Costumes on Boards Off (#1143) `board_costume` has none for MP2's
  boards either, so the pieces, MP3's scenes and the minigames are in the usual clothes. MP2's own scenes (its opening,
  the board's events, the party's end) ask for the board's costume files themselves, so there `of_mp2_scene` says PLAIN
  and `dress_mp2` has all five costumes' entries in the character's dir be the character's own models. Original and All
  dress MP2's boards as MP2 does.
- **MP2's costumes on MP1's boards.** MP1 has no costumes, so six of its boards have the one of MP2's five that fits
  them: Wario's Battle Canyon the cowboy's, Yoshi's Tropical Island the pirate's, Mario's Rainbow Castle the wizard's,
  Eternal Star the space suit, DK's Jungle Adventure and Bowser's Magma Mountain the explorer's. On Peach's Birthday
  Cake and Luigi's Engine Room the players keep their usual clothes. One
  function says which board has which (`board_costume` in src/boards.cpp), and the board, the scenes and the minigames
  all ask it. The piece is made as on MP2's boards, from MP2's file system (COSTUME_DATA: `GuestBoard`'s costumeFs, not
  its fs, which is MP1's). MP1's own scenes (its opening, Boo, Koopa, Bowser, Chance Time, the boards' events, the
  party's end) are dressed for the trip whatever the setting (`play_guest_scene`), in the models made
  for MP1's minigames (below). Bowser's minigame runs in the same trip as his scene: with Costumes in Minigames Off,
  `mp1_goto_hook` takes the costumes off as the scene leaves for its explanation and puts them back on as it returns to
  him. MP3's Last 5 Turns, which an MP1 board has half the time, shows its host and never the players. Costumes on Boards in
  Game Options (Off, Original or All, which it is from the start; an online match's players share the host's) at Off or
  Original, `board_costume` has none for MP1's boards, so the players keep their usual clothes there, in the scenes and
  the minigames too.
- **MP2's costumes on MP3's own boards** (`docs/decisions.md`, 84). MP3 has no costumes either, so four of its boards
  have the one that fits them: Deep Bloober Sea the pirate's, Spiny Desert the cowboy's, Woody Woods the explorer's and
  Creepy Cavern the wizard's. On Chilly Waters and Waluigi's Island the players keep their usual clothes. `own_board_costume` in
  src/boards.cpp says which, by MP3's `current_board_index`, and Costumes on Boards has one there at All alone, as on MP1's. These
  boards make their pieces from the characters' own files, so `dress_mp3` changes the file table on the board and in its
  scenes (`of_mp3_scene`): its opening, Last 5 Turns and the party's end. The minigames go by Costumes in Minigames.
  Story and Duel Mode, whose boards are MP3's too, keep the usual clothes.
- **Waluigi's and Daisy's board costumes.** MP2 made none for them, so `src/costumes.cpp` makes them on the player's PC
  as the ROMs load: their own MP3 model of the level (joints, motion at rest, head) in the clothes of the MP2
  character of the same build, Waluigi in Luigi's and Daisy in Peach's, whose models have the same meshes by name. Each
  part is fitted by a size of its own (Waluigi's longer arms and legs), the hat moved onto their head in place of
  their cap or crown, Waluigi's with the brim on his brows (#972; on Space Land, where MP2's have only their own,
  they keep theirs) and his ears up under it: they lean out, and the hat is turned about his brow, its back higher
  (#1054, `lean_ears`, `tilt_hat`), but whole, never bent, so that it keeps the shape it has on Luigi (#1117), and the
  colours turned:
  Luigi's green to violet, his blue overalls to near black, his L to a Γ (its picture flipped along whichever of its
  sides runs up the hat), Peach's pinks to yellow and orange. The
  wizard's robe and hat are violet on Wario, so Waluigi's robe is near black, his hat a deeper violet than Wario's (its
  texture is the hat's own, `WIZARD_HAT`) and his shoes violet (#549). Neither game draws a face from its back, so what the
  other character's shape leaves open shows the sky: Waluigi's head, open where his cap was, is closed with a forehead
  and hair from that edge up, out to the edge of the explorer's wider hat (`close_head`; the back end of his nose, just over his hair, is moved inside it), a hat's faces are there a second time turned inwards (`line`), and his
  body is wider at the shoulders, to meet his arms. The
  textures get names of their own (`W001…`, `D002…`), since MP2 draws one texture for all of a name and Luigi or
  Peach may stand beside them. The ten are in two places: in the guest's MP2 dirs at 0xD4-0xDD, for MP2's own
  scenes of these boards (docs/characters.md), and for the board view after the files of Luigi's (3) and Peach's (7)
  dirs in MP3's image of the ROMs (`combined_mp2_board_costumes`). One that can't be made is MP3's plain model.
- **The costumes in the party's minigames** (issue 483). MP2 dresses its players for the board alone, and so do we
  unless Costumes in Minigames in Game Options is On (as it starts out; an online match's players share the
  host's). On, a party on one of those five boards, or of MP1's and MP3's with a costume, keeps its costume in every minigame and scene it goes to, whichever
  game's (`party_costumes` in src/combined.cpp): while the scene runs, the entries of the character's own models in its
  dir's file table are the costume's, the high and medium ones the high costume, the low one the low. MP2's dirs are
  changed in its ROM as a stand-in's files are (`dress_mp2`). MP3's have a file table of their own a costume, at the end
  of MP3's image of the ROMs, which its DataDirTbl points at from the board until the party is over (`dress_mp3`;
  `in_party` reads that from the overlay history). MP1 has no costumes of the kind, so its are made as its ROM loads:
  MP2's costume on MP1's own model (`combined_mp1_costume`: docs/characters.md, MP2's costumes on MP1's models).
  MP2's Mystery Land Wario, high, alone names his head as no other model of his does, so a copy names it as the
  others. A minigame that draws a character from files of its own (a car, a tank, a bowling pin, a rider) draws them as
  ever. Bobsled Run (MP1's 0x1D, MP2's 0x1B) is played in the usual clothes from its explanation on
  (`of_guest_minigame`'s list, decision 98): its players push the sled as their own models and ride it as models of its
  own, so a costume would come off halfway. So is Slot Car Derby (MP1's 0x25, MP2's 0x35) (decision 100): its
  cars are the minigame's own, but the head on one is the player's own model's, found by its name (docs/characters.md, A
  head on something else), so the costume's hat came with it, the same one on every player, with little else of the
  character to see. Bowl Over's pins (0x11, 0x0F) and the subs of MP2's Deep Sea Salvage (0x48) have such a head too, and
  keep the costume: each is in its player's own colour. Shell Shocked's drivers are part of their tanks and never wear
  one. `COMBINED_PARTY_COSTUMES` is the setting for a test: 0 off, 1 on, 10 to 14
  that costume in every scene, on any board or none, 15 to 19 an outfit (below).
- **A costume from the coin bank** (issues 484 and 626, `docs/menus.md`). Each character has their own of MP2's five, or
  all of them one of the board outfits (below) over it, which goes over
  the board's own on every board of all three games until it is taken off (`combined_boards_costume` in src/boards.cpp;
  `combined_bank::worn` is the bank's), also with Costumes on Boards Off. Who wears none has the board's, if it
  has one, so a party can hold four different ones, in the minigames too (`dress_mp1`, `dress_mp2` and `dress_mp3` in
  src/combined.cpp dress each player's character on its own). The guests' boards make their pieces from it as from their
  own. MP3's boards make theirs from the characters' own files, so there `dress_mp3` changes the file table on the board
  as it does in a minigame (`of_mp3_scene`), but not in Story or Duel Mode. The party's setup before them (msetup, 0x78)
  has the characters on its star in what was bought alone, as no board is picked yet (`of_setup`, issue 681): the character
  select is the same scene, so `combined_dress_setup` dresses all eight again at each pad flush there. MP2's own scenes ask for the costume of the
  board they are on, so `dress_mp2` puts the worn one in the place of the other four. MP2's opening of a board (overlay
  0x55) shows the players twice: running past as their own models, then coming back as the board's costume's
  (`func_8005DFE8_5EBE8`, by a table of model rows a board). So there `dress_mp2` leaves their own models alone, whether
  the costume is the board's or a worn one (issue 613). Bowser Land has no costume and its opening never makes that
  change, so a worn one shows there from the start. Toad is one model all through, in the board's costume from the
  start, as in MP2. The minigames, their explanation and results go by Costumes in Minigames, as with a board's own. In
  an online match they are the host's, a line a character of the files it sends ("C 3 2": Yoshi, the wizard's;
  `combined_own_files`). The Mini-Game Room of Party Mode has no board to dress for, so only a bought one is worn
  there (`of_room`, decision 136): in the room and on its character select always, in its minigames by Costumes in
  Minigames. Story Mode's room keeps the usual clothes.
- **The board outfits** (issue 556, `docs/decisions.md`, 88). Five more of the bank's costumes, numbered 5 to 9 after
  MP2's: Peach's Birthday Cake, Wario's Battle Canyon, Bowser Land, Chilly Waters and Creepy Cavern, each for sale once
  a party was finished on its board. Only a costume from the bank is ever one: no board puts its own on. The whole
  party wears it or nobody does (decision 105). Off, there on the character select from the start, is no costume at all: with
  it `combined_bank::worn` has none and `combined_bank::colour` no colour in a party, so a board dresses everybody as if
  nothing was bought (decision 113). An outfit is
  the character's own model with other colours, no new shape or picture: `combined_outfit` in src/costumes.cpp turns the
  colours of a decoded model's materials, corners and palettes, one piece of clothing at a time (`DRESSERS`: the
  colours each character's cap, sleeves, overalls, dress, fur or skin have in the three games) to the outfit's
  (`OUTFIT_COLOURS`), light for light, so its shading stays; the letter on a cap stays as it is. The textures it changes
  get names of their own, as Waluigi's and Daisy's costumes' do, but a face's, which MP2 looks up by name. Yoshi's and
  DK's face pictures hold their skin and fur too, so those are dressed beside the model (`combined_outfit_face`): MP3's
  files 0xA3 to 0xAB and MP2's 0xDE to 0xEB of their dirs. All are made as the ROMs load, from each game's own models:
  for the board view after the files of each character's dir in MP3's image of the ROMs (`combined_mp2_board_costumes`,
  which answers with every costume's file, `CombinedCostumeFiles`), and for MP2's, MP3's and MP1's scenes and minigames
  where their costumes are (`append_mp2`, `append_mp3`, `append_costumes`).
- **Party Extras characters and skins wear none on a board** (issue 634). Toad, Baby Bowser and the rest play in the
  place of a character nobody plays, and a costume is picked by character, so on the guests' boards Baby Bowser was a
  Luigi in the board's costume. `player_costume` (mp3-patches/boards.c) first asks MP3's patches (`mp3_mod_file`)
  whether something stands in for the character's own model, and if so gives none: the piece is then that model.
- **The map view and the far shows** (issue 570). View Map, the Star's map view and the events that show the board from
  afar swap the four pieces for flat pictures of the characters in their usual clothes (MP3's `func_800FFF44`, tables
  `D_80101EF0` and, in the Bowser Suit, `D_80101F10`), so costumes were gone for as long as it lasted. The patch of it
  (mp3-patches/boards.c) stands the players' own piece models there when any of the four wears a costume, all four alike,
  at scale 1, where they are as large as their pictures (within 5%). With no costume on, and in the Bowser Suit, MP3's
  pictures stay, Yoshi's in his colour.
  MP3 stands the four at their players' spaces, looked up by number. While a guest's shop, bank or Boo is open
  (`host_event`) that number holds the entry lent to one of Chilly's, so the shopper stood wherever that is: on Mario's
  Rainbow Castle a blank one at the board's middle, on the castle's cloud (issue 962). There each stands where its
  player's own piece does instead, so those who stepped aside for the shop stay aside too.
- **A character's colour** (`docs/characters.md`) goes with these. In one of MP2's five Yoshi has the costume on over his
  skin in that colour, and the others over what shows of their own clothes. A board outfit is colours itself, so its model
  is left as it is (src/yoshi.cpp and src/character_colours.cpp know it by the names `combined_outfit` gave its
  textures), and the icons and portraits are in the outfit's colours as well (`docs/characters.md`).
- **Portraits.** A board window shows MP2's speaker's portrait: the event passes the speaker number MP2's code passes
  (`wl_say(WL_STATION_SPEAKER, …)`), and `wl_window` reads that speaker's data number from MP2's portrait table
  (`MP2_PORTRAITS`, 0xCE798 in its ROM, laid out as MP3's `D_800A25D0_main`). It makes MP3's window for MP3's speaker 0,
  which sizes it for a portrait. The patch of window.c's `func_8005B7B8_main` then loads the guest's picture in its
  place when `guest_portrait` is set, and clears it, so it is only ever that one picture's: the hub's and the setup's
  window backgrounds are loaded there too, and showed the last speaker's portrait after a party quit while his message
  was opening (issue 973). MP2's portraits are 16-bit pictures (RGBA16) and MP3's all 8-bit ones with a
  palette (CI8); MP3's sprites draw a 16-bit one garbled, in scattered pixels and torn rows, while it is scaled, as a
  portrait is while its window grows in (Toad's and the shop keeper's, issue 81). So `guest_sprite_ci8` makes the file
  8-bit in place before MP3 loads it, its colours a palette (each colour's lowest bits dropped only where more than 256
  would not fit; trace 100). MP1's board windows have no portraits of their own, so on an MP1 board the
  speaker is MP3's portrait of the same character (`CHARACTER_IMAGES`), shown as MP3's own: the Whomps' (`CHAR_WHOMP`),
  the Thwomps' (`CHAR_THWOMP`), the lottery's Goomba (`CHAR_GOOMBA`), Koopa's and Bowser's. Windows no character
  speaks in MP1 (the gates, the boulder, the islands' swap, the Piranha Plants' pots, the Event Block found) have none.
  MP3's and MP2's lines for a window with a portrait begin each line with four 0x1A, the room the portrait covers;
  MP1's have none, nor have MP2's few that MP2 shows with no portrait, such as the duel's "OK! Here we go!" (0x214),
  which MP3's window shows with Goomba's. So the dialog window patches (`portrait_room`) give a guest board's line
  that room in a window with a portrait, at each line's and each page's start, where it hasn't it already. Without it
  the portrait hid each line's first letters (issue 179: the duel's Goomba over "OK! H").
- **A guest's random numbers.** A guest is parked between its scenes and minigames and draws none there, so left alone
  each would meet the same few numbers in every party (MP1's first Boo always made the same choice of whom to rob, until
  v0.2.29). Each trip from MP3 therefore draws the guest's next `rand8` state from MP3's (`draw_guest_seed`,
  `guest_random`, `src/combined.cpp`), whose draws go on all through the board and which the two PCs of an online match
  share. The log has each trip's: "the guest's random numbers go on from".
- **A board's own scenes.** Landing on a ! or Bowser space, MP3 sets its scene's overlay going
  (`func_800FF794_shared_board`, Chance Time's 0x6A, Bowser's 0x50) and sleeps while the board is left. On a guest
  board that call is patched: `guest_scene` plays the guest game's own scene in its own code, in place, as MP2's
  minigames play (`mp3-patches/chance_time.c`'s `mp2_scene`), and wakes the lander to go on as after MP3's. On an MP2
  board those are MP2's Chance Time (its overlay 0x34, the lander on the space) and MP2's Bowser space (its overlay
  0x53): Bowser's roulette, played to its end in MP2, and where it lands on his Chance Time MP2 goes on to it in the
  same trip. The coins and Stars a scene moves come back and are given or taken by MP3's rules; the Bowser space's
  outcome comes back with them, and the Appearing Act's Bowser walks at the turn's end as a Bomb's does (boardData's
  byte 15, `guest_appearing_act_take`). Each is traced (40: the scene, the player, what it returned).
  MP3's Bowser Phone leaves the board for the same Bowser overlay, for the player it called (#566), so on a guest board
  that player gets the scene of the board's own Bowser space: MP2's as above, MP1's its overlay 0x46, as on an MP1
  board's Bowser spaces. The phone is an item, used with the board paused and the players' boxes turned to their items, so
  `guest_phone_scene` first lets the board go on and turns the boxes back. MP3 comes back from its scene to a board made
  again; here the board never left, so the phone returns (`item_koopa_phone`) and its user rolls the dice.
- **The wipes around a scene.** A board closes for a scene, and opens after it, with the wipe its own game uses there:
  a shape (`guest_wipe`, the guest's own 64x64 mask drawn by MP3's shape wipe), not MP3's stripes, which tore these
  frames into black bands. `scene_wipe_type` (`mp3-patches/chance_time.c`) has each scene's type, read from both games'
  code: MP1 hands it to its `func_800587EC` as it calls the scene, and opens with the last type used, the one its scene
  ended on. MP1's type n is its data 0/(43 + n), MP2's 0/(20 + n). Each takes 16 frames.

  | Scene | Type, MP1 | Type, MP2 |
  |---|---|---|
  | Chance Time | 5 | 5 (3 with Bowser hosting) |
  | Bowser's: his space, the Event Block's, his visits | 3, his face | 3, his face |
  | Koopa, Boo, Magma Mountain's roulettes | 1, a circle | |
  | Toad's Star, Eternal Star's star keeper | 2, a star | |
  | Eternal Star's happening | 4, a question mark | |
  | The planting and the robbing on Peach's Birthday Cake | 4 out, 1 back | |
  | To the map from the planting or the star keeper, and from it again | 6, 8 frames | |

  MP3's map view ends with its own blinds and opens on the board; MP1 goes from its map to the scene in one wipe. So
  while the map is up for a scene (`scene_map`), `WipeCreateOut` draws MP1's there, the opening after it is left out,
  and the scene plays from the closed screen (`scene_map_closed_take`).
- **The player meeting one of MP1's figures** (#581) stops walking and turns to them as the board closes, and faces the
  camera as it opens again, till the walk goes on. MP1's walk (`func_8005727C`) sets the standing motion once a space's
  event has asked for a scene, whichever it is, so `guest_scene_play` does for all of MP1's; its boards turn the player
  to the figure's space over 8 frames (`func_8004D2A4`) at Boo, Koopa, Toad and Bowser's visits, which `mp1_face` does
  (MP3's `func_800ED20C_shared_board`), and MP1 makes its board anew after a scene, the players facing the camera
  (`func_8004CD84`). The Boo Bell and the Event Block turn nobody.
- **From Toad's Star to the next one's show** (#581) MP1 never shows the board. Where a Star was bought that moves,
  `guest_scene_play` leaves the board closed and its song stopped, and the board's exit to the show, which has a wipe
  out of its own, does without it (`board_leave_closed`, taken by `WipeCreateOut`): a shape wipe starts from the open
  board. With no Star bought, or one that stays (`mp1_star_stays`), the board opens as after any scene.
- **MP1's own scenes.** An MP1 board's ! and Bowser spaces are ? spaces of its own (above), so MP3 sets no scene going
  there: their happening plays MP1's (`guest_mp1_space`), and its Boo places and the Event Block play theirs the same
  way. `combined_mp1_play(overlay, player)` (`mp3-patches/chance_time.c`) closes the board (the wipes, above), and the native
  `combined_mp1_scene` (`src/combined.cpp`) plays the overlay in MP1 as its minigames are played: MP3's players,
  coins and Stars go in, with the party's board in MP1's numbering (`combined_boards_mp1_board`), its turns and the
  lander as MP1's current player, and MP1's overlay history set as if its board had called the scene, so that the
  scene's own `omOvlReturnEx` ends it (`mp1_goto_hook`'s `Kind::Scene`). The coins and Stars it moved come back as
  changes and are given or taken by MP3's rules. MP1's scenes: Chance Time (overlay 0x01, the lander hitting the
  blocks); the Bowser space (0x46), all of MP1's Bowser: his coins, his Star, his Chance Time (Bowser hosting, the
  same trip on to 0x01) and his minigame, played in MP1 too (0x6F, its explanation, and the minigame), whose losers
  pay him 10 to 50 coins, and where nobody loses he takes from the lander or everyone, as MP1's code does (a lander
  with no coins he gives some); Boo
  (0x65), passed at a Boo place: his offer to steal coins from a rival or, for 50 coins, a Star, whose See Map comes back
  as 0x1000 with the window it was picked in (1 his offer, 2 whose coins, 3 whose Star), shows MP3's map and has him ask
  again from that window (`mp1_boo_scene`), at a Boo place, a Boo Bell and an Event Block alike; and the Event Block's
  Koopa (0x60), Boo (0x65 too) and Bowser (0x45); DK's Jungle Adventure's Whomp (0x47); Luigi's Engine Room's door switch
  (0x55); Peach's Birthday Cake's planting (0x4A) and its Piranha Plant robbing
  (0x4C) and its Flower Lottery (0x4B); Yoshi's Tropical Island's Thwomp (0x4D) and its happening (0x4E); Wario's
  Battle Canyon's first cannon firing (0x50), its swap (0x51) and its Fly Guy (0x52), below. It returns 0 where it
  wasn't played
  (MP1 not there), else 0x100, with 0x200 where the
  Bowser space went on to Chance Time, and 0x400 with MP1's minigame number where it went to his minigame. Traced:
  27 a ! or Bowser space (the space, the player, its MP1 kind << 12 and what it returned), 46 a Boo place (the space,
  the player, what it returned).
- **The coin bank's scene.** MP1's and MP2's results (their overlays 0x64 and 0x51) go on from their table to the coins
  and Stars the players kept going into the coin bank. The program plays that part after MP3's Results, on every board
  but in Story Mode and a duel: MP1's on MP1's boards, MP2's on the others, before MP3's picture of the board on MP3's
  (`scene_backdrop`, as the Event Block's scenes have, below, through `mp2-patches/backdrop.c`). MP3's way out of the
  Results (`func_801096AC_boardresult2`, patched in `mp3-patches/results.c`), once black, calls `combined_bank_scene`
  (`src/combined.cpp`), a trip of its own (`Kind::Bank`). The hooks give the guest the players, the places from MP3's
  table of them (0x800CC378), no Bonus Stars, as MP3's Stars have them already, and what the bank held before the party
  (`combined_bank::before`; 0 in an online match, the same on every PC) in the guest's own bank total, put back after.
  All four go in as players, since the guests leave computers' coins out and the bank doesn't. `mp1-patches/bank.c` and
  `mp2-patches/bank.c` leave out the table and what the guest counts and saves on its way out. Neither starts a song:
  MP3's Results' plays on under both (`mp3_music`). MP1's own scene starts none, and MP2's own start of its results'
  song is left out, as it stopped the music and started it over (Trinity #997). The Results' way out leaves its fade of
  the song out then (`HuAudSeqFadeOut`, patched in `mp3-patches/results.c`), and the song goes with the scene's own fade
  to black: MP1's by its music level, MP2's by `combined_music_level` (0x8F001030).
  `COMBINED_NO_BANK_SCENE=1` leaves it out, for the window over the Results in its place.
- **The coin bank's scene with a special bank** (`docs/menus.md`, The special banks). It is MP1's on every board then, as
  MP2 has no such boxes, with the board's own picture behind it off MP1's boards. `mp1-patches/bank.c` sets which box
  stands there (0x800ED147: 1 the Lucky Box, 2 the Casino Box, which its Mushroom Bank gave) by
  `combined_bank_special_scene(what)` (0x8F001010: 0 the bank in use, 1 the party's Stars in coins, 2 what the bank
  gave). The Player Bank and the Winner Bank are the plain box with the Lucky Box's words. MP1's boxes go by the coins
  alone: here the Stars' coins fall in after the players', and the box's turn is about them all
  (`func_800FA5E0_ResultsEternalStar2`). The Lucky Box's, the Player Bank's and the Winner Bank's coins are in the bank
  before the scene, which shows them. The Casino Box's bet is the scene's own, MP1's light over half, the same or twice
  as much until a player presses A or B (by itself after 150 steps), so the bank is put right by what the guest's
  total says as the scene ends (`combined_bank::bet`, `src/combined.cpp`); where no scene plays, it leaves the coins as they are.
- **The picture behind the Event Block's scenes on MP2's and MP3's boards** (`scene_backdrop` in `src/combined.cpp`,
  `mp1-patches/backdrop.c`; #547). MP1 has a picture for each of its own boards only, so those scenes play as on DK's
  Jungle Adventure (where their characters stand is by board too), but each 64x48 tile MP1's `func_8004A394` would
  decompress takes the pixels of a picture of the board's own game's instead, the one behind its results (MP2's
  backgrounds 4, 12, 18, 26, 32 and 39; MP3's 4, 7, 10, 13, 16 and 19), decoded by that game's own decoder as the
  scene starts (`combined_background_picture`, `src/logos.cpp`), so Background Colors' Full Color finds its samples
  too. They fit as they are: MP1's pictures have one camera (20 degrees, from 46 up and 500 away) and these are drawn
  from as good as the same angle (20 degrees, 82 up and 820 away).
- **MP3's status boxes in MP1's own scenes** (`mp1-patches/panels.c`, decision 60). MP1's scenes make the boxes
  themselves (`func_800543D8`, and the three that move, colour and number them), so those are patched to draw MP3's:
  its torn ticket, faces, digits and rank pictures, in the colour of the space the player last landed on, and the
  three held items under a box at the top and above one at the bottom. The pictures are MP3's own files, read from its ROM as
  the program runs and put behind the slots' faces in MP1's cartridge space (`take_panel_files`, `src/combined.cpp`);
  the patch asks for one by MP3's number (`combined_panel_file`), a face by MP1's character (`combined_panel_face`)
  and a held item by the player's (`combined_panel_item`, none outside a board's scene). MP3's boxes stand a little
  further out than MP1's, so the scenes' places for a box at a corner, or off the screen by one, are MP3's.
- **The Boo Repellant in MP1's Boo** (`mp1-patches/boo.c`). The player MP1's Boo is sent to, who holds one, uses it
  without being asked, as in MP3: the little Boo with the can sprays him, he says MP3's line, and goes back with
  nothing. A Star's 50 coins stay paid, as in MP3. The item is gone from the box, and `combined_item_used` tells
  `src/combined.cpp`, which takes it from the player in MP3 as the scene comes back. His howl, his pulling and the
  spray are MP3's own effects (`combined_mp3_sound`, #842): MP1 has none of them, but MP3's sound driver goes on under
  MP1's scenes for the board's music (`mp3_music`), so it is given them before its next frame, and they are heard at the
  level the music has there. The driver's own part of each frame (`func_80006E30_main`) always runs
  there, in a scene that asks for no effect too: without it an effect gets a voice and is never heard, and one still
  sounding at the switch never ends (#994).
- **MP3's status boxes in MP2's own scenes** (`mp2-patches/panels.c`, decision 61): the same for an MP2 board's Chance
  Time, Bowser space and Last 5 Turns, whose boxes MP2's main code makes (`func_8005FAB4`, `func_8005FCE8` and those that
  number, colour and end them). MP3's pictures are behind MP2's files of dir 0x0A in its cartridge space
  (`guest_dirs::append_panels`). MP2's boxes had room for one item, a sprite left hidden, as Bowser's scene pulses a box's
  first 12 sprites: the three items are sprites of their own after those. MP2's right corners are 7 left of MP3's, and
  are MP3's here. The items stand above a box at the bottom and below one at the top, whoever's it is
  (Chance Time puts the giver's at the top and the getter's at the bottom), but below all four in Last 5 Turns, which
  stacks them at the left.
- **Practice on MP1's rules screen** (`mp1-patches/practice.c`, decisions 67 and 77). R on the rules (overlay 0x6F)
  turns the text window to a page of practice's own, as MP2's and MP3's does, and back; its process (`func_800F7C58`)
  is in C for it. START there calls the minigame with the rules themselves under it in the overlays' history, as MP1's
  boards have their results there: every MP1 minigame leaves by `omOvlReturnEx(1)`, so each comes back on its own. The
  players, `GwCommon` and `GwSystem` are kept in the rules' set-up (`func_80060088`, before it reads which minigame it
  is for) and put back there after a practice, so its coins and records are gone, and the trip from MP3, still under
  way, sees only the real game. They are kept from before the rules set the players up, not as the practice starts:
  Deep Sea Divers' (overlay 0x30) turn the teams, 0 and 1, into places, 0 to 3 (0x800FA0E4), and done twice left one
  player with place 4, out of the minigame, and player 1 in it twice (#542). R in a practice is read from the pads as they were read (0x800ECE08),
  as many minigames clear the buttons of a player who waits, by the object of the messages over a minigame, which each
  of them has. The "PRACTICE R" button, the page's "QUIT R" and its title are MP2's pictures (`FROM_MP2` over their
  numbers, `combined_panel_file`), "QUIT R" over a minigame MP3's.
- `tools/guest_patches.sh` adds `mp1-patches/*.c` and `mp2-patches/*.c` to MP1's and MP2's patches for the combined
  program only. Their natives, whose addresses are the guest's own and apart from MP3's of the same number: 0x8F000F00
  `combined_panel_file`, 0x8F000F04 `combined_panel_face`, 0x8F000F08 `combined_panel_item`, 0x8F000F0C
  `combined_item_used` (MP1's only), `combined_mp3_sound`, 0x8F000F20 (MP1's only), `combined_game_guy_space`, 0x8F000F28 (MP1's only), `combined_stand_in`, 0x8F000F10
  in MP1 and 0x8F000F14 in MP2, and `combined_voice`, 0x8F001034, and `combined_toad_drummer`, 0x8F001038 (MP2's only),
  and `combined_groups_dealt`, 0x8F00103C (MP1's only).
- **Where a party starts.** Every player on the first space of the path the board's own game starts them on
  (`MB1_SaveInit`'s `guest_start_path`): MP1's board setups put them on path 1 on Peach's Birthday Cake, 6 on Yoshi's
  Tropical Island, 2 on Wario's Battle Canyon, 8 on Luigi's Engine Room and 18 on Eternal Star, and on path 0 on the
  other MP1 boards and every MP2 one, as MP3 does on its own. Path 0 on those five boards is mid-board (Peach's by the
  Goomba, Yoshi's on the Thwomp's bridge).
- **Koopa at the start and Bowser's visits on an MP1 board** (`GuestMp1Koopa`, `mp1_bowser_visit`), as MP1's own
  events at their spaces (`guest_own_event`). Koopa counts the times the start is passed (`boardData` bytes 4-5, bit
  15 once his scene has been shown), and as MP1 does: in the last five turns he gives 20 coins on the board, and
  otherwise the first pass and every tenth plays his scene (overlay 0x5F, with the count as MP1's `boardWork[31]`, which
  pays 10 coins, and on a tenth pass 20, 10 more each tenth after, 50 at most) and the others give 10 coins on the board, with MP1's words and MP3's
  Koopa portrait. Without MP1 there to play the scene he gives 10 on the board. Bowser's visit is his scene of the board:
  DK's (0x48, 10 coins), Peach's detour (0x49, 20), Yoshi's island place (0x4F, 30), Wario's cannon (0x53, 20) and Luigi's (0x54, 20), each taking all the player has
  where that is fewer, and on Bowser's Magma Mountain his Roulette of Fate (0x5B), which takes coins or a Star as it
  stops. Toad's Star at the star's place, on every board but Eternal Star (its keepers, below) and Mario's Rainbow
  Castle (its top's scene, below), is his own scene (overlay 0x44, `mp1_star_scene`), as MP1's boards go there, on the star's
  wipe both ways: Toad close up before the board's backdrop (Yoshi's by the island he is on, Wario's by the plateau of
  the chain the player is on), the Star for 20 coins, its fanfare, and his View map, which shows MP3's map and comes
  back to him. A Star bought then goes on as MP3's: its place is marked used and the board leaves for MP3's show of the
  next Star's place, but not on a board where the Star stays where it was bought (`mp1_star_stays`: Peach's Birthday
  Cake's and Mario's Rainbow Castle's one place, and Yoshi's Tropical Island's, which moves only with the swap), whose
  exit `GuestStar` drops: MP1 shows no next Star there, and MP3's show would only point at the same place again. The
  walk goes on at once, the board's song playing on. Where MP1 can't play it, the Star is MP3's (`MB1Ev_StarMasu`) with MP1's lines (below). Traced:
  47 Koopa (the passes, the player, what the scene returned, 0 on the board), 48 a Bowser visit or Toad's Star (the
  space, the player, the scene << 12 | what it returned).
- **Bowser's Multiplying Toads** (the Bowser space roulette's outcome 5) does what it does in MP2, on the board as it
  plays (`multiply_toads`): the Stars' order is shuffled, the Star at its first place and a fake Toad at its last
  (Baby Bowser's, always another place), each on a Star space with a mark on the map, and Bowser says there are now
  two. The fake is MP2's Toad too (`MB1_StarGuideCreateAll` makes him after the real one, so MP3's star code and items
  still reach the real one in `D_8011FA70`). Both say "Are you calling me a fake?" first; the fake (`fake_toad_event`)
  then offers his Star for 20 coins, and paid, goes up in smoke as MP2's Baby Bowser (model 0x1D, in his own motion),
  who says he tricked you, and stays standing at the place, Baby Bowser's (above); no Star is given. Buying the real Star clears the fake (`MB1Ev_StarNextPos`), as in MP2. boardData's byte 9
  on a guest board is the fake's place + 1, saved with the party. Traced (45: the fake's place, the Star's, the answer,
  -2 when Multiplying Toads lands).
- **The game's own lines in MP3's events.** Where a board's character is MP3's routine with the guest's words, MP3's
  window calls (`MBWinInsertOpen`, `MBDlgWinExecY`, `MBDlgWinCreate`, `MBDlgWinInsertCreateY`, patched copies of
  FFB10.c's) swap MP3's message for the guest's (`guest_line`, a table of MP3's id and the guest's) and show the guest
  speaker's portrait. On an MP2 board: Toad's at the Star (`star_lines_on`), the Koopa bank's (`bank_lines_on`: MP2 draws no
  figure at its bank, so it plays `mp2_bank_event`, MP3's `MB1Ev_BankMasu` without its shell house 0x32 and coin
  Koopa 0x35: the camera goes to the board's bank and he speaks with his portrait only), the
  Koopa shopkeeper's (`shop_lines_on`), Boo's while his event plays (`boo_lines_on`), and the duel's
  (MP3's Goomba's "time to duel", "no coins", "here we go"). MP3's shop is Baby Bowser's Joint a third of the time,
  which MP2 hasn't: that one stays MP3's, his lines, portrait and voice. MP2 draws no figure in its shop, and none is
  drawn here: `MB1Ev_ShopMasu` turns the camera to the shop, makes its house and keeper there and has him greet only
  on Chilly's two shop spaces (119 and 124, which no guest's shop has), so `GuestShop` does the turn and the greeting
  as MP2 does, rolls who keeps the shop so that he greets in his own voice, and the routine goes on with the lines and
  the sale. Its "View the Map" is `MB1_ComShopEnterChoice`'s, patched: the routine itself takes a player on
  neither space for one using the Cellular Shopper, whose map closes at once off the item menu and leaves the board and
  its camera paused. The bank and the shop play on one of Chilly's two pairs (space and stand) by swapping its spaces with the
  guest's (`host_event`; the board's drawing finds each space's own entry meanwhile, `guest_masu`), the other pair where the guest's numbers meet the first: Pirate Land's shop is passed on its
  space 115, Chilly's first shop keeper's (0x73), so it plays on the second (124 and 110). No guest's bank or shop meets
  both; one that did would play nothing (traced 6: the space, Chilly's, the stand). Traced (35: the shop, 1 the Koopa
  or 2 Baby Bowser, the coins). Their voices are MP2's too: `HuAudFXPlay`
  plays MP2's effect for MP3's as the character speaks (`guest_voices`: Toad's 0x11E greeting when the player can buy a Star, else his 0x120 "Whoa!", as MP2 picks them; the Koopas' 0xE6, Boo's 0xEB),
  and the rest of the event's sounds (coins, the Star's fanfare) stay MP3's. A line MP3 has and MP2 hasn't stays MP3's, as do the
  ones MP3's routine draws itself (the duel's opponent, wager and winner). On an MP1 board where MP1 can't play its
  Star's scene, Toad's at the Star are MP1's too (`mp1_star_lines`); MP1's windows have no portraits and its sounds aren't MP3's to play, so he has MP3's
  Toad's portrait (`line_speaker`, CHARACTER_IMAGES' 3, for the Millennium Star's 0x16) and voice (0x298, MP3's shop
  Toad's welcome, for the Star's 0x159).
- **Forks.** `guest_choose(left, right)` is MP3's fork choice between two paths, returning the one taken, for a
  board's own events that end in one (DK's Whomps and gates).
- **The board's own events.** `guest_events_add` asks `guest_own_event(fn)` for each `OWN` event. It returns the MP3
  port of that MP2 routine, or NULL to leave the event out. A ? space calls `guest_happening` when the board's setup
  sets it, and does nothing otherwise.

## The board's own events, rebuilt

A board's events are rewritten as MP3 code calling MP3's board API, with the MP2 routine read for what it does, not
translated line by line. MP3 calls worth knowing:

| Call | Use |
|---|---|
| `MBDlgWinInsertCreate(speaker, text, …)` | Takes a message pointer as well as an id, so `combined_board_message`'s text can be shown. |
| `MBModelDispOn` / `MBModelDispOff(Object*)` | Show and hide a model. An object's `flags & 8` is only a state bit and hides nothing. |
| `MBMoveMasuSet` + `MBPlayerPosFixSet(p, 0)` | Put players on a space as MP3 lays out players sharing one. |
| `WipeCreateOut` / `WipeCreateIn(0, 16)` | Fades, as MP3's own events use them: its stripes. |
| `guest_wipe(picture, out, frames)` | A wipe through one of the guest's own masks (its data number), as its own events use them. |

The guest's text is read from its ROM at run time: `guest_message` reads the game's message table and maps the few
bytes where its window codes differ from MP3's. A 0x11 in MP2's text is MP3's insert 0, so the caller passes the
player's name. MP1's 0x11 is left out, unless the id has 0x10000 set: then it is kept as insert 0 for the caller's
own text, as for Yoshi's Tropical Island's tolls. The speaker is MP2's own number for its portrait (Portraits, above);
-1 shows none, as an MP1 board's windows do for now.

State a board keeps across turns goes in `GwSystem.boardData`. It is saved with the party and cleared at its start.
Chilly uses bytes 0 to 3. A guest board has its Game Guy spaces and its duels on any turn in byte 3 (`GUEST_OPTIONS`:
0x01, 0x02), and MP3's own boards have the duels in byte 14's 0x40 (`OWN_DUELS`); both are 0 in a party saved before
they were there. A guest board's own take the bytes below byte 17, and one board plays at a time, so they can
share: Western Land keeps its train's station in byte 16, DK's Jungle Adventure its Whomps' sides, Peach's Birthday
Cake its Flower Lottery, and its plants' owners in bytes 10 to 15 (3 bits each), Yoshi's Tropical Island its two
tolls in bytes 12 and 13 and its star's island in byte 14, Pirate Land its Thwomps' tolls in bytes 12 and 13,
Wario's Battle Canyon its cannons' targets in byte 16, Space Land its speed traps in bytes 12 and 13 and its beam's
countdown in byte 14, Mystery Land its cursed players in byte 12 (a bit each), Horror Land its time in byte 12 and its Whomps' ways in
byte 13, Luigi's Engine Room which colour of its doors is shut in byte 16's bit 0, Bowser's Magma Mountain its eruption in
byte 16 (the lander's turns left until the spaces are blue again in bits 0-1, the lander in bits 2-3),
Mario's Rainbow Castle who stands at its top in byte 14 (bit 0, Bowser), Eternal Star its layout (plus one) in byte
14's bits 0-1 and its Stars won in byte 16 (a bit each), Bowser Land its signs' ways in byte 12, its parades so far in
byte 13 and the rounds until the next in byte 14 (and what its bank is owed in MP3's `GwSystem.bank_coins`). An MP1 board keeps its Event Block's space (plus one) in
bytes 6 and 7, the party's MP1 options in byte 8 and who misses their next turn in byte 9 (a bit each, `MP1_POISONED`;
on an MP2 board that byte is Bowser's Multiplying Toads' fake Toad). Byte 17, the last, is which board the party plays
(`GUEST_SAVE_BYTE`): `MB1_SaveInit` writes it at a new party's start (0x80 with the guest's number, 0x80 alone for
Chilly itself), and `guest_board()` plays the board it names, so a party resumed after the program restarts is on its
own board whatever board select or `COMBINED_BOARD` says. The program's side reads it the same way (`party_board` in
`src/boards.cpp`): anything it gives a party's board goes by that, never by `chosen`, board select's pick, which a
continued party hasn't (issue 210: every line of its board's events was empty). A 0 there (a party saved before it was kept) plays board
select's pick. Its 0x40 (`NO_BOMB`) is the party's Bowser Bomb turned off, on MP3's own party boards too, which leave
the byte's other bits 0 (`mp1_turn_start` sets it there, at the party's first turn); a party saved before that was kept
has it 0, the Bomb on. Its 0x20 (`NO_ITEMS`) is an MP1 board without items, in the same way, which leaves the low five
bits for the board. The array is 18 bytes long, so there is no byte 18.

### Western Land

Its train stands at one of three stations. Each station's track is a path, the engine at its start, its car behind.

- **A station** (`WlStation`): asks the player to pay 5 coins and ride. The rider leaps into the car and out of it as in
  MP2 (`mp2_leap`: the jump's motion, 20 frames there, MP3's own jump at MP2's 5.5 up and 0.5 down a frame, some 27
  high), and turns in the air to face the camera in the car, whichever way the track runs there, and the station as
  they get off. While the train runs they face its way, as its car does. Under the block is MP2's line of help,
  "A...Hit Block" (MP3's help line for its dice, with those words). The rider hits MP2's direction block
  (`wl_direction_block`): MP3's star block, made with MP2's model (`guest_block_create`) and hit as MP3's dice are. It
  goes back one time in six, as in MP2, and shows MP2's sign for the way over the player's head with MP2's sound for it.
  The sign comes out of the block as it bursts, swells to half its size again and settles in 20 frames (MP2's
  80045F54), and the driver speaks 30 frames after the burst.
  The train runs, knocks the players on its way back to the start, and the rider gets off at the next station. As in
  MP2 the engine puffs MP2's smoke (its model 0xA015C, at the stack, growing and fading, with 0x399) at each space it
  leaves, at MP2's pace (2.0 a frame), and the players it knocks are dazed (MP3's board motion 4, MP2's own number) from
  the hit until the start shows them again, while the rider (or who landed on the ? space) cheers once (motion 5). The
  knocked players are others than the current one, and MP3's `MBPlayerMotionSet` moves the current player alone (as
  MP2's own 8005DD68 does), so their motions are set on their models (`guest_player_motion`: MP3's `MBMotionSet`,
  MP2's 80044494), as MP2's are. A
  computer player answers as MP2's (`wl_station_cpu`): never under 25 coins; else by where the star is from that
  station, riding toward it, staying when it is near, and riding one time in two otherwise.
- **The happening** (`wl_happening`): on a ? space, the train runs forward from its station.
- **The Hootenanny** (`WlHootenanny`): pay 20 coins; the players are gathered on the space, walking up from space 76.
  As in MP2 (its 8011025C on) they all cheer (motion 5), and behind its circle wipe the others are put on the space
  before the payer's and stand, and the one who paid is left alone on the space sat dazed (motion 4) as the wipe opens,
  then stands again. A computer player pays
  as MP2's: one time in 20 (an easy one in 5), never with the star at MP2's place 3 (an easy one in 10).
- **Chance Time, Bowser, Boo and the duel**, MP2's as on every MP2 board (A board's own scenes and The game's own
  lines, above). MP2's duel starts as MP3's does, when two players share a space in the last five turns (on any, with Same-Space Duels on), the one who
  lands picking the opponent and the wager, so only its lines are MP2's.

### DK's Jungle Adventure

Its own events, as in MP1, with MP1's text. Its Chance Time and Bowser spaces and its Boo (spaces 10 and 129) are
MP1's own, played in MP1 (above), and so are its Koopa at the start (passing space 121) and Bowser's visit (passing 130).

- **Whomps** (`DkWhomp`): three, each standing on one of a fork's two paths (spaces 116, 126 and 133). With 10 coins
  the player picks a path (`guest_choose`); on the Whomp's, the Whomp asks for 10 coins to step aside, and without
  them the player takes the other path. The asking is MP1's own scene (0x47, `dk_whomp_scene`: the Whomp close up
  before the player, pay, refuse or See Map, as MP1's board plays it with 10 coins and its path picked), played in MP1
  with the Whomp in `boardWork[15]` and its place in `boardWork[w]`, which it turns when paid; without MP1, the Whomp's
  window on the board. Passing the Whomp's path (`DkWhompPass`) moves it to the path just taken. It moves as MP1's
  (0x800F8114, `dk_whomp_step`): its walk motion looped (dir 0 file 0x68), 10 frames turning to its place, 25 walking
  there, 10 turning back to its fork; it had slid there at 2 a frame with no motion (#226).
  A computer player takes MP1's way (`dk_whomp_cpu`, a table for each Whomp): by the path it blocks, where the star is,
  its coins and its steps left; on the Whomp's path, it pays.
- **Gates** (`DkGate`): two, at 122 and 123. With 20 coins the gate sinks and the player picks a path, through it or
  past it; with fewer, past it.
- **The boulder** (`dk_happening`): on a ? space, MP1's boulder, as its overlay plays it (its func_800F8A00 and the
  run, func_800F869C): it rolls down its track at 20 a frame, faced down it (its Object's rot, which MP3 draws as a yaw
  alone: no spin, as MP1 gives it none), and bounds once in place at the track's sixth space (up at 38, down at 2 a
  frame), turning there to its last stretch. Each player on the path below faces it until it comes within 310 of
  their space, then runs ahead of it at 20 a frame, faced the way they run: a jump from space 124 to 125, a stop at 36
  to look back, and past the path's end on over the bridge to the next space on path 9 (63), where they stay. It starts to
  roll 13 frames into the scene's 16-frame fade in (`DK_DROP`): MP1 counts 30 frames from the event's start, while its
  camera's own process fades out and in. Players
  other than the current one run beside the path, at MP1's places for them (60 off on x and z), with the same motions
  (`guest_player_motion`; MP1's stood stiff there: `docs/decisions.md`, 59). About ten seconds. A lander it pushed ahead
  gets 63's 3 coins and a blue panel; one off its path a green one.

### Peach's Birthday Cake

Its own events, as in MP1, with MP1's text. Its star is bought from Toad passing space 80, as in MP1; it has no shop of its own,
bank or Boo. Its Chance Time and Bowser spaces, its Koopa at the start and Bowser's visit on the detour are MP1's own,
played in MP1, as on DK's.

- **Piranha Plants** (`peach_happening`): its 14 ? spaces each have a pot beside them (`peach_spot_at`,
  `peach_pot_at`, MP1's own pot order). Landing on one with no plant, a player with 30 coins is asked to plant one in
  MP1's own scene (0x4A, played in MP1 with the pot as its current pot, `peach_scene`): the seed planted and the plant
  growing in it, MP1's own motions. Its "See Map" answer comes back as 0x1000 and shows MP3's map, then the scene asks
  again, as in MP1; a plant comes back as 0x800 with the pot's owner (`combined_mp1_scene`). Without MP1 there, MP3's
  window asks on the board (a computer player plants as MP1's, `peach_plant_cpu`: two turns or more from the end by its place, the
  pot and its coins, on the second-last only when the richest rival is 40 coins behind it or 50 ahead, on the last
  never). Landing on another player's plant, the plant takes one of the lander's stars and gives it to its
  owner, in MP1's own scene (0x4C: the plant bites, and the Star goes to the owner), or on the board without MP1. On one's own plant, or with no stars, nothing happens. The owners are kept 3 bits a pot (from bit 3 * pot) in bytes 10 to 15
  (the player plus one, 0 for none), and the plants are shown again when the board is set up. Each plant rocks in its
  own motion from the frame MP1's table gives its spot (`peach_flower_start`), so they don't rock in step. Each plant's sign stands
  as MP1's does, towards the camera (not the ? space: it can be seen from its front only), leaned back 30 degrees and to
  its side by MP1's table (`peach_plant_lean`), and has
  its owner's face, MP1's own sign models (0x1D-0x22); Waluigi's and Daisy's, which MP1 hasn't, are made from Mario's with
  their status box face as the 0x4C scene's are, in MP3's image of MP1's ROM (`board_signs`, GuestBoard's `signs`), each
  texture named apart (its name's last letter W or D): the game keeps one texture of a name, and both drew the first loaded.
- **The Flower Lottery** (`PeachLottery`): passing space 81, the Goomba takes 10 coins (all of them under 10, none at
  0) and the player picks one of the seeds left. Four seeds, one of them Bowser's, drawn again once all four are taken
  (byte 16: the taken seeds in bits 0-3, Bowser's in bits 4-5, and 0x40 once drawn). Bowser's seed sends the player
  down path 2, the detour, where Bowser visits (MP1's scene); the others go on along path 0. It is MP1's own scene
  (0x4B, played in MP1, opened and closed with MP1's circle wipe): the Goomba close up with the four seeds over it, the
  ones taken hidden and greyed in its window, the fee and the pick (a computer's too) its own. The lottery goes in as
  MP1's boardWork[18..23] (the seeds left, Bowser's, each seed's taker; undrawn or all taken, MP1 draws them itself)
  and comes back in the low byte as byte 16's, with 0x800 for Bowser's seed (`combined_mp1_scene`; traced as 30: what
  the scene returned, won, the new byte 16). Without MP1 there, the Goomba asks in MP3's window on the board (traced as
  30: the seed, won, byte 16), which can't grey a choice out, so the seeds taken are left out of the list.

### Yoshi's Tropical Island

Its own events, as in MP1, with MP1's text. Two islands, each with a place (spaces 74 and 76): the star's, with Toad
beside it, or Bowser's. Its Boo and its Chance Time and Bowser spaces are MP1's own, played in MP1 (above).
Its Koopa at the start is MP1's own, and Bowser's place is his visit, MP1's own scene (`YtiPlace`).

- **Thwomps** (`YtiThwomp`): two, each at a fork (72 and 77) whose second path crosses a bridge to the other island.
  The player crosses paying more than the Thwomp's toll, which is then what was paid. With the bridge picked, the
  asking is MP1's own scene (0x4D, `yti_thwomp_scene`: the Thwomp close up, Pass, Don't Pass or See Map, and how
  much, up to 50), played in MP1 with the Thwomp in `boardWork[2]` and both tolls in `boardWork[0]` and `[1]`;
  paid, it sets `boardWork[3]`, and combined_mp1_scene returns 0x800 with the new toll in its low byte, and the
  Thwomp is up as the board opens again (`yti_scene_over`). Without MP1, the Thwomp's window on the board, where
  MP3 has no picker, so the least is paid, and the toll rises by one each crossing. A computer
  player takes MP1's way (`yti_thwomp_cpu`: by its steps left, the star's island, its coins over the toll and its
  place) and pays MP1's amount (`yti_pay_cpu`: 1 to 4 over the toll, more the more coins it has). Without
  enough coins the Thwomp sends the player along the island. The Thwomp is up while the player crosses and comes down
  behind them on the bridge's first space (`YtiThwompClose`), as MP1's: up 1000 over its space (MP1's 200), risen at 50
  a frame (its scene raises it 10 a frame), and dropped from still, 50 a frame faster each frame (MP1's 10, at
  0x800F7B4C), a slam of six frames. It had stood 60 up, its own height, so it stayed down on the bridge and the
  player walked through it (#226).
- **The star** (`YtiPlace`): bought at its place, MP3's star event. It stays where it is when bought:
  `MB1Ev_StarNextPos` does nothing on this board.
- **The swap** (`yti_happening`): on a ? space, Toad and Bowser trade islands, and the star moves with Toad. It is
  MP1's own scene (0x4E, Bubba's trick, told in MP1's words before the island Toad leaves), played in MP1 with Toad's
  island in `boardWork[5]`; the board opens again with the two traded (`yti_scene_over`), Bowser facing his place
  and Toad the screen, as he stands from the start: his lean back towards the camera (`guest_toad_face`) is a tilt his
  facing doesn't turn, so turned to his place he lay on his side (#228). Without MP1, MP3's version on the board: MP1
  has a Cheep Cheep carry Toad; here they leap.
- **Its Yoshis**: the pink one (0x72) on space 61 and the blue one (0x73) on space 60, each turned to face the other
  as MP1 turns them (`yti_face`, which also turns Bowser to his place). They are low shells made to be
  seen from the front only: turned away, MP3 culls their back faces and only scraps of them are drawn.

### Pirate Land

MP2's own events, from its overlay 0x41, with MP2's text and portraits. Its Chance Time, Bowser, Boo and duel are MP2's
as on Western Land.

- **Thwomps** (`PlThwomp`): two, each guarding a fork (spaces 120 and 122) from beside its shorter path. The Thwomp
  rises with MP2's sound and asks for more coins than its toll; paid, the toll becomes what was paid and the Thwomp
  sinks, and the player takes its path. MP2 lets the player pick how much, up to 999; MP3 has no such picker, so the
  least is paid, as on Yoshi's Tropical Island, and a toll stops at 254, a byte's (bytes 12 and 13). Unpaid, or without
  the coins, the player goes the long way round, and the Thwomp sinks when they pass space 16 or 23
  (`PlThwompGone`). A computer player decides as MP2's (`pl_thwomp_cpu`): by where the star is, its steps left and,
  far from the Thwomp, the coins it has to spare past the toll; and it pays what MP2's does (`pl_thwomp_cpu_pay`), 1 to
  4 more than the toll, the more the richer. The Bowser Bomb's Bowser goes the long way round, and no Thwomp rises
  for him.
- **Sushi's ride** (`PlRide`): landing on one of spaces 3, 20 and 29 (MP2's own event there, not a ? space's), Sushi the
  shark surfaces off the shore, takes 5 coins (all the player has under 5, a free ride with none) and carries the
  player across the sea to the next of the three. As in MP2 the player walks to the shore, Sushi comes up facing them
  and turns to his way once paid, they leap on and off (`mp2_leap`), and walk on to the space. His splash is MP2's sound; MP2's model there (0x7D) is a plane at
  the water line that draws nothing but its depth, carried with him. The three are plain blue in MP2, so nothing there
  says the ride is coming: here each has the white ? of MP2's ? space over its blue (`guest_dock_marks_draw`), on the
  board and in the map view, cut out of its green as the shops' chest is (`green_mark_cut`). Only the picture is
  changed. They stay type 1: they pay a blue space's 3 coins, count as blue for the minigame's teams, and don't count
  toward the Happening Star.
- **The cannons** (`pl_cannon`): on a ? space along one of the two shores below the pirates' cannons (9, 12, 15, 60 and
  63, or 25 and 47), that cannon fires at each of its shore's spaces a player stands on, and every player there is
  knocked back to the start: MP2's burst (its sprite 0xA015F) shows over each one as it is hit, each flies off
  without a stop while the next ball is on its way, and they are dazed (as the train's) until the start shows them
  again.

### Wario's Battle Canyon

Its own events, as in MP1, with MP1's text. Five plateaus, four with a cannon between them and the next, and Bowser's
in the middle. Its Chance Time and Bowser spaces, its Boo, its Koopa at the start (passing space 88), the fare
Bowser takes at his cannon, the party's first cannon firing, the swap and the Fly Guy are MP1's own, played in MP1
(above), the board's MP3 version left for where MP1 can't play. A cannon's shot is MP1's, at the board's walking zoom
all through, as MP1's board has the one (`wbc_load_in`, `wbc_fire`, `wbc_land`): the player hidden in the barrel and
MP1's own model of them looking out of it (0x45 and on, Mario's to DK's; Waluigi and Daisy, whom MP1 has none of, stay
hidden in it), the camera on the barrel; the shot's smoke out of the muzzle (MP1's model 0x67, its puffs as MP1's),
that model gone with it and the boom; the camera held on the barrel, then scrolled evenly to the plateau the cannon
is aimed at (`wbc_scroll`), the player never seen in the air; the target set there, and the player dropped onto it
from high above, the camera moving onto the space as they fall, a short rumble and no sound as they land. The Fly
Guy's ride is the board's: the player rises with him, and the camera glides with them (`wbc_fly`, `wbc_glide`).

- **Cannons** (`WbcCannon`): four, at spaces 101, 90, 107 and 103. Passing one, the player jumps in and is fired to
  another plateau: the cannon's target, one of two sets the ? spaces swap between. The player picks the landing space
  on that plateau with A as a marker hops over its spaces (`wbc_target`; a computer player after half a second), from
  its blue, red and ? spaces off the paths back to the cannons, as MP1 picks them (trace 28: the plateau, the space;
  trace 29 at each step of a shot: the space, 0x5701 to 0x5705, the camera's zoom in thousandths).
  The first firing of a party is MP1's own scene where MP1 is there (0x50: Wario's first orders as the player climbs
  in, played with the cannon, its body's model and the targets), the board opening on the player in the barrel
  (`wbc_scene_over`) to fire them; else MP3 says those orders. The later ones say MP1's short ones on the board, the
  screen fading out as the player jumps in and back in on them in the barrel, as MP1's does. The player turns to the
  cannon with no close-up.
- **Bowser's cannon** (`WbcBowser`): at 94, on Bowser's plateau, Bowser first takes his fare, his visit (MP1's scene 0x53:
  20 coins, all the player has where that is fewer), then the cannon fires the player to any of the four. His scene
  ends with the shot, so the board opens again on his plateau with the player gone and their steps left hidden
  (`wbc_bowser_back`, before the wipe back), and the camera scrolls (`wbc_scroll`) to the plateau they are fired to,
  where they set the target and drop onto it, as from a cannon; the steps left show again over them once they land.
  Where MP1 isn't there to play the scene, MP3 says his line and fires the player itself.
- **The Fly Guy** (`WbcFlyGuy`): passing 89, a player with 10 coins can pay him to fly them to Bowser's plateau, or to
  bring another player to their space (trace 35: the player, the choice). It is MP1's own scene where MP1 is there
  (0x52, `wbc_fly_guy_scene`), played with the targets, the Star's place, the steps left and who is on path 3; it
  takes the coins and its computer chooses. Its See Map shows MP3's map and it asks again at the menu it was asked
  from (its event 2 for the second). After the ride the board opens on Bowser's plateau, where the player sets the
  target and the Fly Guy brings them down; a player brought is at the space before (`wbc_scene_over`). Where MP1
  isn't there, MP3's window asks: it can't grey a choice out, so
  without 10 coins the paid ones are left out of the list. A computer player chooses as MP1's (`wbc_fly_guy_cpu`):
  the ride only with the star at its place 7, a rival brought (one of the place it aims at, on path 3) only with the
  star at its place 2 or 4, or 1 once the targets are swapped, by its coins, its place and its steps left; else nothing.
- **The target swap** (`wbc_happening`): on a ? space, the four cannons turn to their other targets (trace 29). It
  is MP1's own scene where MP1 is there (0x51: one cannon close up, then another, played with the targets before it),
  the board opening with every barrel turned (`wbc_scene_over`); else the camera goes to each cannon in turn and it
  turns there, over 30 frames, MP1's orders (0x1C4, 0x1C5) said at the first two.
  Byte 16 keeps which set they aim at (bit 0) and whether a cannon has fired yet (bit 1).

### Space Land

MP2's own events, from its overlay 0x45, with MP2's text and portraits. Its Chance Time, Bowser, Boo and duel are MP2's
as on Western Land. Its two gates (spaces 4 and 1) take a Skeleton Key, MP3's gate event (`GuestGate`); its three
two-way forks are MP3's.

- **The Bowser Coin Beam** (`SlLaser`): passing one of spaces 69, 95, 74 and 101, the countdown over the station's
  hub (space 120) goes down one as MP2's sound for it starts, the player standing still; its number is its model's texture's frame (MP2's animation file
  0xA/0x1E8, `b004_0400_DEF`, as Woody Woods' count shows its number). At 0 it starts again at 5, and Bowser fires from
  his station's gun (by space 112) along the beam's path (MP2's 22 spaces, `sl_beam_path`): MP2's beam model, aimed
  from the gun at the path and stretched each frame from the gun to its tip, sweeps the path at MP2's speed (3 a frame)
  with the camera on it and on past its end; every player standing on it with coins loses them all. With nobody on it, or nobody on it with
  coins, he holds his fire, with MP2's line for each. Before it fires it charges as MP2's does (`sl_beam_charge`):
  two of MP2's pictures over the gun, a glow (0xA01EC) growing from nothing and a ring (0xA01EB) closing in on it again
  and again, faster each time, for 100 frames. As in MP2 the camera is on the gun itself meanwhile (not on space 112), and
  the hub (space 120) is back in view for his line and the coins lost. The view goes to the station and back through
  MP2's Bowser-face wipe (its wipe 3, `guest_wipe`), and the countdown shows MP2's red 0 while the beam fires, its 5
  again only after. A player hit falls down dazed (MP2's board motion 4) and cries 0xFC, and is up again behind the
  closing wipe. The countdown is kept as the passes so far in byte 14.
- **The Snifit Patrol** (`SlPatrol`): passing space 7 or 3, the Patrol's Snifit offers to set a speed trap on that
  road for 5 coins; set, its cruiser (MP2's 0x84) comes out from the Snifit's post over 20 frames to the trap (space
  133 or 136), facing its way, and stays there until the police car runs (none is on the board with no trap). A
  computer player answers as MP2's (`sl_patrol_cpu`), by where the star is and its coins. The traps are bytes 12 and
  13.
- **The police car** (`SlPolice`): landing on one of the roads' ? spaces (10 and 87 on the first road, 30, 37 and 40
  on the second; MP2's own landing event there), the car runs down the road, and each player standing on it rides from
  where it passes them to the road's end (space 53 or 28), as MP2's riders (8010FE08): each faces the car until it is
  within 31 of them, then runs ahead of it along the road at its speed (MP2's places beside the road's line, 80111AB4),
  and at the road's last space but one peels off to the end space while the car goes on. With the road's trap set, the
  car runs at 3 (not 2.5) on past the Snifit's cruiser, which gives chase from the road's 13th space (8010FBD8), the
  road runs further (riders off at space 61 or 55), and the trap is taken up. The car and the cruiser turn to their
  next space over 5 frames at each of the road's corners (the cruiser too as it leaves its trap for the road), by
  their facing (`rot`, a direction as MBVecDirGet writes, `guest_yaw`), not its y alone. The camera stops following once the car heads for the last space. The
  players' panels are hidden while it runs, which opens and closes through MP2's question-mark wipe (its wipe 4,
  `guest_wipe`); once that has closed the sirens fade out, as MP2's do.
- **The hub's fork** (`SlFork4`): at space 120 the player picks one of four ways with MP3's arrows (Chilly Waters'
  four-way window). A computer takes MP2's way (`sl_hub_cpu`): its three tables for the first three ways in turn, by
  where the star is, its coins, its steps left and a Skeleton Key, else the fourth.

### Mystery Land

MP2's own events, from its overlay after Space Land's, with MP2's text, portraits and sounds. Its Chance Time, Bowser,
Boo and duel are MP2's as on Western Land. Its two gates (spaces 107 and 110) take a Skeleton Key, MP3's gate event
(`GuestGate`); its fork at space 112 is MP3's.

- **The zones' warps** (`MlWarp`): landing on one of a zone's ? spaces (42, 64, 1 and 6 in the first; 22, 27, 29 and
  34 in the second; 41, 47, 50 and 55 in the third; 63, 65 and 71 in the fourth), the player thins to a line in MP2's
  sparkles with its sound and is gone, MP2's square wipe (its type 6, 16 frames) closes on the middle and opens on the
  zone's warp space (15, 39, 56 or 0), where the sparkles are already at work, and there they widen back in, as MP2's
  0x8010E738 does. The fifth set (73, 76 and 78) sends them to any of the four. MP3 puts a player's size back to 1
  every frame (a process each player's model comes with), so the event holds it off with the player's `stat` bit 4
  (`ml_size_hold`), or neither the thinning nor the widening shows. After the event MP3's landing turns the player to
  the camera and pays the blue space they were set down on, as MP2's does: it looks their space up again once a
  landing's events are over. A test's ? space (`COMBINED_BOARD_HAPPEN`) isn't such an event, so it pays nothing.
- **The Slow Curse** (`MlCurse`): passing a shrine (space 105 or 111), MP2's voice offers to curse a rival for 5 coins.
  The player picks who from the others not cursed already, or looks at the map first; a computer player never casts
  it, as MP2's never does (`docs/decisions.md`, 50). MP2's curse, a see-through hooded figure, then fades in over the
  cursed player, who shudders (MP2's motion 4), and from the curse's message on it circles over their head, as MP2's
  does (`ml_cloud_mover`: 5 degrees a frame, its circle growing out to 5 from the head). At their next turn's start they roll
  MP3's slow dice (1 to 3), with MP2's line, and it fades away. The cursed players are byte 12.
- **The UFO** (`MlUfo`): passing a relic (space 103 or 109), the player can pay 10 coins for a ride. As in MP2
  (0x8010F910), they walk up onto the relic's top (its pad, space 89 or 88) and pay, and the UFO, only its shadow (MP2's
  `ufo_kage`), slides in over them; its beam comes down and they are drawn up into it, thinner and taller (their size held as in a warp). The players' panels hidden, the
  camera follows the shadow at MP2's 2 a frame to the other relic's pad, where the beam sets them down, the alien
  speaks and flies off, and they walk down to that relic's space and on from there, with no fade, as MP2's has none.
  One ride in six it goes wrong and leaves them at the far corner (space 72), with the alien's line for each.

The curse's figure, the shadow and the beam are MP2's models at MP2's size, at MP2's offsets from the player (MP3 draws
a board model at a tenth of its scale, as MP2 does); a distance on the board is MP2's too, as the spaces' are.

### Horror Land

MP2's own events, from its overlay after Mystery Land's, with MP2's text and portraits. Its Chance Time, Bowser, duel
and Boos are MP2's as on Western Land. Its two gates (spaces 3 and 20) take a Skeleton Key, MP3's gate event
(`GuestGate`); its forks at spaces 0 and 15 are MP3's. Its events play MP2's sounds where MP2's Horror Land code
plays them (Sound effects, above), and Big Boo's voice is the Boo's.

- **Day and night**: MP2's clock (byte 12) moves on at each round's end, MP2's -3 event (`HlTime`), which MP3 calls
  after the last player's turn: two rounds of day, then two of night. As it turns, under a fade, the background swaps
  to MP2's night picture (21) and back, the Whomps change, and MP2's line says so. A ? space turns it at once
  (`hl_happening`), as in MP2.
- **The time's medallion** (`hl_medal_main`): MP2's picture of the time at the top centre of the screen (160, 36):
  the sun for day's first round, the sun over a cloud for its second, the moon for night's first, the moon over a cloud
  for its second, as MP2 draws it (its 8005F954 from 8005FE10, the picture by byte 12). It changes as the time does and
  hides with the players' panels.
- **The Whomps** (`HlWhomp`): three, at the forks at spaces 4, 16 and 9, each blocking one of its two ways (a bit
  each in byte 13). By day, a player who picks the blocked way can pay 5 coins for the Whomp to step to the other;
  one who declines, or can't pay, goes the open way. At night magic holds them where they stand, and the blocked way
  stays shut. The Bowser Bomb's Bowser takes the open way. Passing a Whomp's place by day (`HlWhompPass`) moves it there, behind the player, as in MP2. A Whomp
  steps as MP2's (`hl_mover`, its 8010F548 and 8010FB24): it turns to its new place over 10 frames, walks there over
  30 and turns to face its fork over 10, waddling all the while in its walk motion (MP2's 8/192, `guest_motion_start`).
  It faces its fork as it stands (MP2's 80106A5C), so the one at space 5 is
  side-on to the camera as it speaks; the player turns to it from the fork, the camera closer (1.6). A computer
  takes MP2's way at each fork (`hl_whomp_cpu`, by where the star is) and, on the blocked way, pays, as MP2's does.
- **Mr. I** (`HlMrI`): passing its spaces (1 and 13), the player can pay 10 coins by day, 5 at night, and Mr. I rolls
  across the board on the ground to the other Mr. I's place at MP2's speed (2.5 a frame, `hl_mri_roll`), the camera
  moving on as fast to the other side and back. Every player standing on MP2's route runs ahead of him once he comes
  near, along the route to space 109 or 99. As in MP2 the camera comes closer for it (1.6) and the players' panels are
  hidden while he rolls; the steps left are hidden from the turn to him until he has gone, ride or not (`dk_turn_back`).
  A computer goes, as MP2's (`hl_mri_cpu`), when the star is on the other side (from space 1
  only with 30 coins).
- **The Mansion** (`HlMansion`): passing its door (space 14) by day, the player can pay 10 coins to light its lamp,
  which turns the board to night. A computer pays as MP2's (`hl_spend_cpu`): the more coins, the likelier, 7 times in
  10 with 50.
- **The dance** (`hl_dance`): at night, passing the graveyard (space 19, the day Boo's place), the player can pay 10
  coins for the ghosts' dance, which turns the board back to day. A computer pays as at the Mansion.
- **The Boos**: by day the Boo is at spaces 2 and 19, at night at 7 and 8 (MP2's two Boo tables); passing a place
  it isn't at gives MP2's hint where it will be (`HlNoGhosts`).
- **Big Boo** (`HlBigBoo`): passing his statue (space 21) at night, the player can pay 15 coins for him to steal
  coins from every rival, with MP3's Boo's mash for each, or 150 coins for a Star from each rival who has one. By day
  he sleeps, and says so. A computer chooses as MP2's: the Stars when it can pay and two rivals have one, else the
  coins when its rivals have 15 between them, else nothing.

The night Whomp, Mr. I and Big Boo are MP2's models at MP2's size (Big Boo the Boo's, at twice its size).

### Luigi's Engine Room

Its own events, as in MP1, with MP1's text. Eleven doors, red and blue: one colour is shut and the other open, the red
shut at the party's start (byte 16's bit 0 is the colour shut, 0 red). It has no bank, nor a shop of its own. Its Chance Time and
Bowser spaces, its Boo, its Koopa at the start (passing space 94) and Bowser's visit (passing space 96, MP1's scene
0x54) are MP1's own, played in MP1 (above).

- **The doors turn over** (`luigi_doors_show`): at each round's start from the second round on, on one of its three
  door ? spaces, and for 20 coins at a door switch. The camera looks at the doors from space 103 while they rise and
  sink, and MP1's line says which colour is shut. The round's start is MP3's `MBMasuEventCall(-2, 7)`, which calls
  `combined_round_start` (bowser_bomb.c). A new round's `MBStart` has cut the board's view to nothing by then (the
  scissor's sides together, 1063F0.c's `func_800F2834_shared_board`) for the first turn's start to slide it open, so
  only the status boxes and messages would show: the turnover opens it (`func_800F27D0_shared_board`) and cuts it again
  after. `MBStart` has also put every player on the middle of their space, and MP3 stands those sharing one round it only
  after that event, so `combined_round_start` stands them so first (`MBPlayerPosFixSet`), for the doors and for Bowser
  Land's parade alike (#812). To see it in a test, force an MP3 minigame with all eight roulette slots,
  `COMBINED_ROULETTE=3:0x12/3:0x12/...` (eight times), and play it out.
- **Door ways** (`LuigiDoorWay`): five forks (107, 104, 106, 111 and 103) whose way is the door's: open, the player
  goes through it, shut, the other way. At 103 with its door open, the player picks a path.
- **Door switches** (`LuigiDoorSwitch`): passing 113 or 109, the player is asked to pay 20 coins to turn the doors
  over. With the coins, the asking is MP1's own scene (0x55, `luigi_switch_scene`: the switch's robot close up beside
  the player, pay, refuse or See Map, as MP1's board plays it with 20 coins), played in MP1 with the switch in
  `boardWork[0]` (0 the one at 113), the doors' count in `boardWork[2]` (1 until they first turn over, odd with the red
  doors shut), the star's place and the steps left, which its computer's answer reads; paid (`boardWork[1]`), the doors
  turn over on the board as before. Its See Map shows MP3's map and the scene asks again. Without MP1, the switch's
  window on the board, whose "See Map" choice does the same, and a computer player answers as MP1's
  (`luigi_switch_cpu`): by the switch, whether the doors have turned over yet this party (bit 1 of byte 16), where the
  star is, its steps left, its coins and its place. Without the coins, the switch says so on the board, as MP1's.
- **The pipe** (`LuigiPipe`), MP1's 800F8258: the player turns to face the screen over 8 frames and sinks into the
  pipe at 10 a frame to the floor. Hidden, it slides under the board to space 98's pipe at 20 a frame in a straight
  line, and the camera, following it as it follows a walk, pans across the board after it, with no wipe (MP1 moves its
  camera no other way). Shown again, it rises out of that pipe at 10 a frame and walks on along the board's
  path 5, jumping down off it as MP1's walk jumps (on an MP1 board a jump is MP1's, above), as onto a pipe.
  A player in the Bowser Suit is hidden and shown by the suit's own model (`wl_player_shown`, every board's way of doing
  it): theirs stays hidden until the suit comes off (issue #774).
- **The warp pipes**: MP1's five (model 0x16) at spaces 98 to 102, on the floor as MP1 sets them.
- **The steam** (`luigi_happening`), MP1's 800F87A4: on its ? spaces 62 and 61, once the camera rests, the ? space
  goes (blank, the grate under it showing) and the steam puffs out of it, `luigi_puffs`: 20 of MP1's model 0x57, one
  every 2 frames, each rising 9 a frame, drifting up to 6 a frame on x and z and fading out over 26 frames. Ten frames
  on, the pad shakes, and the player, on their back with their legs kicking, turns away from the screen and is blown
  up: a hop of 45 a frame less 3 each frame (315 at its top) over 30 frames, along a straight run to the upper path's
  first or second space, which the camera follows (not the hop). Landed, they sit, shake their head and get up; then
  the ? space comes back, and the blue space the player now stands on pays (A ? space that moves its lander, above).
  Both motions are MP1's own, files 0x49 and 0x68 of the character's dir, on MP3's model (`mp1_player_motion`):
  Waluigi's are Luigi's and Daisy's Peach's; Party Extras' characters and a player in the Bowser Suit sit dazed, MP3's
  motion 4, instead. Its other ? spaces turn the doors over.

### Bowser's Magma Mountain

Its own events, as in MP1, with MP1's text. It has no bank, nor a shop of its own. Its Chance Time and Bowser spaces, its Boo (at
space 68), its Koopa at the start (passing space 72) and Bowser's visit on the Bowser Course (passing space 71, MP1's
scene 0x5B, his Roulette of Fate) are MP1's own, played in MP1 (above).

- **The eruption** (`magma_happening`): on its ? spaces (1, 10, 21, 39 and 51), where no eruption is on, played as
  MP1 plays it (its 0x800F7EB8 and the processes it starts), on the board: MP1's question-mark wipe onto the volcano
  from Bowser's place on it (space 65), Bowser's eruption motion (MP1's own, from its files) and the crater's fire
  (space 79); the camera rises to the crater, the screen flashes red twice (MP1's picture), and two volleys of fireballs
  rain from high onto the board's middle (its path 9, never walked), drifting as MP1's do; the board's blue spaces
  (its path 10) turn red, the camera comes back down, and MP1's line, then the wipe back to the player. They are blue again at the lander's second turn's start from then (`magma_turn_start`, from
  `guest_turn_start`), with MP1's line; a ? space while one is on says MP1's "Nothing happened". A party resumed with
  one on draws them red again at its setup.
- **The roulette forks** (`MagmaRoulette`): passing space 73, 75 or 77, the player picks a way (MP3's fork, the
  computer's by MP1's tree, Paths above). One of each fork's ways is MP1's shortcut, and taking it plays MP1's own
  roulette (its scene 0x5A, the fork's index as its `boardWork[0]`): 10 coins for a spin, won the shortcut, lost or
  turned down the other way. With fewer than 10 coins MP1's line says so, and the player goes the other way.
  `combined_mp1_scene` reads MP1's result (its `boardWork[1]`) and returns it as 0x800.
- **The road roulette** (`MagmaCourse`): passing space 81, at path 5's end, MP1's own roulette (its scene 0x59)
  picks the Bowser Course (path 6, past Bowser's visit) or the other (path 7). Without MP1 there to play it, one or
  the other at even odds with MP1's words.

### Mario's Rainbow Castle

Its own events, as in MP1. They say nothing but at the top, in MP1's scene of it. Every way up the
board ends at the castle's top (space 60), its one Star's place, where Toad or Bowser stands (byte 14). Its forks
(spaces 61 and 62) are MP3's, read from MP1's (`is_split` knows MP1's shape as well as MP2's). Its Chance Time spaces
(14 and 52), its Boo (59) and its Koopa at the start (passing 63) are MP1's own, played in MP1 (above).

- **The castle's top** (`MrcTop`): passing space 60, the player turns to the lift (a cloud), hops onto it (MP1's
  800F7430: 8 frames, about 100 high) and rides it up to the stand, standing still (MP1's hidden spaces 3 and 4), and
  MP1's own scene of the top plays (0x57, in MP1, its castle-top byte 800ED154 set from byte 14 before it): with Toad
  there, close up on him, the Star for 20 coins, MP1's fanfare (a sound, not a song, so the board's song plays
  on under it, above); with Bowser, his visit (40 coins, all the player has where that is fewer). Toad's See Map comes
  back as 0x1000 with the top not turned, and shows MP3's map, then the scene asks again without his greeting (its event
  1, `MRC_ASK_AGAIN`), as MP1's does. Once he is answered, and after Bowser's visit, the
  castle's top then turns round in the scene to bring the other to the front, and the scene's end reports who it left
  there (`combined_mp1_scene`'s 0x800: Bowser), which `mrc_scene_over` puts at the stand while the screen is black, so
  the board opens on it. Lakitu then carries the player down to the start (space 58), where the walk goes on. Its wipes
  are MP1's: out on Bowser's face for his visit, the star for Toad's, and back on the one the scene closed with (Bowser's face where it left him at the top, else the star). Where MP1 can't play it, the Star is MP3's star event
  and the swap is drawn on the board (`mrc_swap`); a Star bought there asks for MP3's next-star show (the board's exit,
  `D_80105664_shared_board` and `D_800D530C_main`), which `GuestStar` drops (`mp1_star_stays`), as MP1 shows no such
  show: its one star place never moves, so the show would only point at the top again, Bowser there now.
  Lakitu's ride (`mrc_ride_down`) is MP1's 800F7774: the camera holds still (MP1's focus mode 0) while the cloud the
  player stands on slides off to the left (MP1's 800F76F0: from 8 frames on, 30 a frame for 40 frames) and the player
  falls, 3 a frame faster each frame for 24 frames, out of sight. Lakitu, 60 above them and 60 behind (away from the
  camera, `mrc_lakitu_over`), flies them back up past the camera for 35 frames, steered as MP1's 800F75E4 steers
  (`mrc_steer`), to the warble (0xE5). The iris closes (MP1's fade type 1, 8 frames: its circle, data 0/44, drawn by
  MP3's shape wipe, `guest_wipe`, not MP3's stripes) and opens on the start as Lakitu lets them go from 300 over it:
  they fall onto it with a short rumble and no sound while he flies off to the back, and once they are up the camera
  follows them on (MP3's focus mode 1, MP1's func_80056E30(1)). The player faces the screen for it and moves as MP1's
  does, by its own two motions, each character's files 0x1E (from standing to head down, held at its end from the fall
  until they hit the start) and 0x1D (face down on the ground, then up), put on MP3's models as the steam's are
  (`mp1_player_motion`, above). Party Extras' characters and a player in the Bowser Suit, who have no such motions, are
  tipped over whole instead, dazed (`mrc_tip`). Traced (111) each frame: the phase << 8 | its frame, the player's height
  and Lakitu's over them.
- **The swap** (`mrc_happening`): on a ? space, Toad and Bowser trade places in MP1's own scene 0x56, played in MP1
  as Eternal Star's ? space is (`guest_scene_play`): close up on the castle's top, which turns half round to bring the
  one behind it to the front, Bowser roaring. Its castle-top byte (800ED154) is set from byte 14 before it, and byte 14
  set from it as the scene ends (`mrc_scene_over`), before the board opens again. Its wipes are MP1's (fade types 2 to 4, 16 frames, the masks 0/45 to 0/47): the board closes on a
  question mark (its board's 800F740C), the scene opens through it, and closes on Bowser's face where it left Bowser at
  the top, else on the star, the board opening again the same way. Where MP1 can't play it, the swap is drawn on the
  board instead, Toad and Bowser each spinning away and back in, the Star's figure going and coming with Toad.

### Eternal Star

Its own events, as in MP1, with MP1's text. It has no bank, nor a shop of its own. Its seven Stars are each at a star space of their
own (79 to 85), with its keeper beside it: Baby Bowser (MP1's model 0x79, in his own motion) at MP1's place for him
(spaces 1 and 4 to 9), turned to the board camera and tilted back towards it as MP1 makes him (its `func_8004CDCC`,
`guest_toad_face`), and marked on the map. Turned to face his Star's space instead, he stood side on to the camera,
and nobody saw him on the board, only in the Star's scene (#227). Its Bowser spaces (19, 23 and 32), its Mushroom spaces (30, 57 and 63) and
its Boo (86) are MP1's own, played in MP1 (above); its Mini-Game spaces (18, 20 and 56) are MP3's Item spaces, as on
every MP1 board. MP3's one star place (the `BoardEntry`'s) is the first Star's (85), its figure hidden and its star
event never played. The party's opening star show, which on every other guest board points at its star place, is
its Baby Bowsers' own (Eternal Star's show, above). The board's layout, which way its warps send the walk, is one of three, chosen at the party's start and
kept in byte 14.

- **A Star** (`EsStar`): passing a star space whose Star isn't won, the camera turns to its keeper, and MP1's own
  scene (0x5E) plays: 20 coins for a dice duel, a Star won or lost. Its "View map" answer comes back as 0x1000
  (`combined_mp1_scene`, from the scene's own flag) and shows MP3's map, then the keeper asks again, as in MP1. A Star
  won (byte 16, a bit each) leaves its space an MP1 Chance Time space and its keeper gone, until all seven are won, when
  all are back, and the Baby Bowsers' show tells so (Eternal Star's show, above) before the walk goes on.
- **The warps** (`EsWarp`): passing a path's end (spaces 66, 68, 69, 73, 74, 75, 77, 94 to 96, 98 and 99), the player
  spins out and back in at the first space of the path the layout gives it, and walks on from there.
- **The forks** (`EsFork`, spaces 53 and 89 to 92): the player's pick of the two ways, the computer's the way to the
  nearest Star not won (`es_star_distance`, which follows the warps by the layout).
- **Bowser's visit** (`EsBowser`): passing space 87, MP1's own scene (0x5D) plays; then Bowser sends the player back
  to the start's path, and the warps change to another layout, which he tells with MP1's line.
- **The ? spaces** (`es_happening`, 14, 26, 42 and 52): MP1's own scene (0x5C) plays, and every player is set down at
  the start's path's space after the start (space 10) before the board opens again, as in MP1 (`es_happening_moved`).
  They stay hidden until the picture has opened, then all four spin in at once as from a warp (`es_spin_in`, which the
  warps and Bowser's visit use too).

### Bowser Land

MP2's own events, from its overlay after Mystery Land's, with MP2's text and portraits. Its Chance Time, Bowser,
duel and Boos are MP2's as on Western Land, its regular Item Shop (space 140) is MP3's,
and its two gates (spaces 148 and 132) take a Skeleton Key. The Bowser Bank is its own, so MP3's bank isn't on the
board. A player in the Bowser Suit (MP3's, `itemTurn`) is Bowser to its events, as MP2's is: they serve him free.

- **Bowser's Parade** (`bl_parade`, from MP3's round start, `combined_round_start`): every fifth round (byte 14 counts
  the rounds down), its floats come out of the castle's door (space 146) to the office (130) and run the route the
  three signs set home past the end's spaces: MP2's lead float (0x7B), five more by the parades so far (byte 13, MP2's
  four line-ups, `bl_lineup_make`: the first Bowser's head and shell and three of 0x91-0x96 in a shuffled order) and a
  clone of the lead at the rear. Only the lead moves, at 2 a frame (a 1.3th of that heading across the screen); each
  float behind is where the lead was 15 frames before the one ahead (MP2's ring of the lead's places, `bl_trail_back`),
  so they keep MP2's spacing and turn where it turned. The Koopa Kid at the front and the rear (0x7B) has no motion in
  its file: MP2 makes it with a list of three (0x800B1 to 0x800B3) and loops the second, its dance, which
  `bl_koopa_make` gives it (made without, it stood frozen, #961). The middle piece of the third line-up's Wiggler and the
  five floats of the fourth start on in their motions, as MP2's (`bl_float_phase`). The camera stays on the castle for the first leg, follows the
  lead, and glides to space 128 as the lead reaches the start. Every player standing on its way faces the lead until it
  is within 20 of their space, then runs on ahead of it at its speed (MP2's motion 2, voice 0x111), space by space,
  each at their own offset by their order along the route, to the start and onto space 128, where they turn to the
  front and cheer (motion 4, voice 0xFC) as the floats go on. They owe 2 coins for each space of a kind a player stops
  on that they run to and 2 more at the start, each count popping two of the bank's coins (0x6C) out of them, and pay
  what they owe or all they have, all at once. With nobody on its way it is called off.
  It opens and closes as MP2's does (its wipe type 3): a cut to black, an iris in the shape of Bowser's face (MP2's
  data 0/0x17, drawn by MP3's shape wipe, type 0xC, in place of its Boo: `bl_wipe`), and that iris closing and a cut
  back after it. As MP2's, the camera is on space 0x73 as the face opens, MP2's fanfare (0x40F) plays, and its title
  shows before Baby Bowser speaks (`bl_title`: MP2's picture 0xA0220 at the screen's middle and five fireworks, its
  models 0x9C to 0x9E over the castle, each with its bang, 0x409); the players' panels are hidden till it is over.
  The fanfare and its crowd never end by themselves: as MP2 does before that closing iris, every sound effect is faded
  out over 30 frames (MP3's `func_80007EC0`, MP2's 0x80015950).
- **The Parade Planning Offices** (`BlOffice`, passed: spaces 130, 150 and 152): for 5 coins (Bowser free) the
  office's sign turns to another way (byte 12). The first's has three ways, the player's pick of the
  other two shown as a fork's arrows at their first spaces (39, 60 and 40); the other two each have two. Not on the
  last turn. After the first office, the player's own way at its fork (a computer's MP2's, `bl_fork_cpu`: by where the
  star is, whether the parade comes next round its way, its steps left and its coins). A computer answers as MP2's
  (`bl_office_cpu`): at the first office by the way its sign points, at the others mostly keeping the sign's way
  toward it, and its new way at the first is either at random. The Bowser Bomb's Bowser passes the offices by; his way
  at the first's fork is MP2's, by where the first player stands (`bl_fork_bowser`).
- **The Bowser Bank** (`BlBank`, spaces 44, 68 and 49, sharing one debt): passing, a loan of 5 coins, added to the
  debt (Bowser is given 20); landing, the whole debt paid, or all the player has, or with no coins a Star, and the
  debt cleared. Its counters' piles of coins (MP2's model, five at each) shrink as the debt grows.
- **Bowser's Item Shop** (`BlItemShop`, passed: space 131): an item at random for its price (12 coins, the Warp
  Block 17) or all the player has, or free with none: a Mushroom, a Skeleton Key, a Bowser Bomb (never two on the
  board, and none in a party that has it off), a Warp Block or the Bowser Suit. Bowser gets a Golden Mushroom, a Skeleton Key, a Magic Lamp or a Boo Bell,
  free. A full hand of three is turned away.
- **The show** (`BlShow`): landing beside its entrance (spaces 9, 10 and 12) the barker walks the player in, to space
  89; landing in its yard (92 to 96), out to 63.
- **The pipes** (`BlPipe`, the ? spaces 0, 5, 65, 46, 86, 84 and 82): the lander hops onto the pipe beside it (the
  background's, `mp2_leap`) and sinks into it, turning to the camera, and rises out of one of the five places' pipes,
  not their own, and hops down, where their turn ends. As MP2's: no shrinking, a sink and a rise of 20 frames, shaking, MP2's pipe model in the
  pipe meanwhile drawing nothing but its depth, hiding them below its top. A test's ? space plays the nearest pipe's
  (`bl_happening`).
- **The Bowser Bank's banker**: MP2 makes no model of its own for him; what stands at the bank is the board's
  background's.
- **The Star's show**: Baby Bowser shows where the Star is, as on every MP2 board (MP2's Star show, above), in his own three pages (0x6B2 at the party's first Star, 0x6B3 at the next, 0x6B4 while the
  fake Toad is out) and his word (0x363), with no faces to change.

Its signs, its bank's piles of coins and the parade's floats are MP2's models, at MP2's places. Its MP2 sounds are a
pipe's (0x408, as the player jumps in and again as they come out, as MP2's 8010ECC4 plays it) and an office's sign
turning (0x404, its creak, as MP2's office plays it when the sign starts to turn).

## Board select

Board select has a page for each game, MP1's first, flipped with L and R, and a window over the picture naming the
page's game. It opens on the page and board last shown, the first time on MP1's. Each page holds all of its game's
boards: MP1's eight, MP2's six and MP3's six. A guest board shows its own game's picture, name, difficulty and story,
read from that game's ROM:

- MP2's slots, in the order MP2's records and Sound Room list its boards (Pirate, Western, Space, Mystery, Horror,
  Bowser), not that of its board numbers (Western first), are in `src/boards.cpp`'s `slots` table. Each has its MP2
  message (name, difficulty and story, as MP2's board select shows them) and its picture (main file system dir 9, files
  30-35: sprite files MP3 reads as they are).
- MP1's are its messages 652-658 and 660 and its pictures (dir 9, files 17-24): each picture is a model file whose
  four 64x32 textures tile, 2x2, into one 128x64 picture.
- The names and difficulties are put in MP3's look: the name green and set off (`0x05 0x0F` ... `0x16 0x19`), the
  difficulty red. MP1's difficulty line, a fourth line MP3's window doesn't show, becomes its stars beside the name.
  In this font ';' is the star and '{' a colon.
- A guest's picture is scaled to MP3's picture height, and up to half as wide again.

A guest board with no `BoardEntry` yet is dimmed, makes the buzzer sound and can't be picked. Picking a guest board picks
the host for MP3 and tells the program the guest. The pages are Party mode only, and a game's page shows only with its
ROM; Duel keeps MP3's boards, its own six. MP3 opens Waluigi's Island (the save's flag 0x31) and Duel's Backtrack (0x30)
when Story Mode is finished; here both are open from the start, the flags neither read for it nor set.

## Testing a board

Environment switches for a run, read in `src/boards.cpp`:

| Variable | Effect |
|---|---|
| `COMBINED_BOARD=mp2-western-land` | That guest board for every party (board select can't change it): `mp2-western-land` (1), `mp1-dk-jungle-adventure` (2), `mp1-peachs-birthday-cake` (3), `mp1-yoshis-tropical-island` (4), `mp2-pirate-land` (5) `mp1-warios-battle-canyon` (6), `mp2-space-land` (7), `mp2-mystery-land` (8) `mp2-horror-land` (9), `mp1-luigis-engine-room` (10) `mp1-bowsers-magma-mountain` (11) `mp1-marios-rainbow-castle` (12), `mp1-eternal-star` (13) or `mp2-bowser-land` (14). |
| `COMBINED_BOARD_START=<space>` | Every player starts one space before that space. |
| `COMBINED_BOARD_KEY=1` | Everyone starts holding a Skeleton Key. |
| `COMBINED_BOARD_COINS=1` | Everyone starts with 40 coins. |
| `COMBINED_BOARD_HAPPEN=1` | The board's blue spaces become ? spaces, all but one in eight, or more where that would leave fewer than 13 blue (MP3's three hidden blocks each need a blue space other than the others' and its own last ten), and look it (on an MP1 board, its marked kind's picture). On an MP1 board, when the start space is a Mushroom, Chance Time or Bowser space, they become that kind, and when it is a Mini-Game space or, with the `battle` option, a Battle space, they become that: `COMBINED_BOARD_START=45` on DK's Jungle Adventure makes them Mushroom spaces, `COMBINED_BOARD_START=39` on Mario's Rainbow Castle Mini-Game spaces. On an MP2 board, when it is an Item, !, Battle or Bowser space, they become that: `COMBINED_BOARD_START=41` on Western Land makes them Item spaces, `COMBINED_BOARD_START=44` on Western Land makes them ! spaces, `COMBINED_BOARD_START=42` Battle spaces, `COMBINED_BOARD_START=39` Bowser spaces. On either's board, with the `gameguy` option and a Game Guy space as the start space, they become that: `COMBINED_BOARD_START=41` on DK's Jungle Adventure, `COMBINED_BOARD_START=65` on Western Land. |
| `COMBINED_BOARD_BOMB=1` | The first player starts holding a Bowser Bomb, which goes off at the first round's end. |
| `COMBINED_BOMB_WALK=<steps>` | The Bomb's Bowser comes at every round's end, on any board, MP3's own too, with no Bomb held, and walks that many steps (up to 1000), to see him pass every space of a board. |
| `COMBINED_MP2_ITEM=<item>` | MP2's Item minigames pay that item of MP2's (0 to 9; 3 the Bowser Bomb), whatever is won, on any board. Read in `src/combined.cpp`. |
| `COMBINED_BABY_BOWSER=<space>` | On an MP1 board or one of MP3's own, the Bomb's Bowser starts at that space, or with `playerN` at the space before player N's. |
| `COMBINED_BOARD_BONUS=1` | MP3's Bonus on, so an MP2 board's hidden blocks are there. |
| `COMBINED_BOARD_TOADS=1` | On an MP2 board, Bowser's Multiplying Toads' fake Toad at the Star place `COMBINED_BOARD_START` names, the Star at the next place in the order. |
| `COMBINED_BOARD_BABY=1` | On an MP2 board, Baby Bowser at the Star place `COMBINED_BOARD_START` names, the Star at the next place in the order. |
| `COMBINED_BOARD_NIGHT=1` | On Horror Land, the party starts at night, its day's two rounds past. |
| `COMBINED_BOARD_PARADE=1` | On Bowser Land, Bowser's Parade comes at the first round's start, not the fifth's. |
| `COMBINED_BOARD_TRAP=1` | On Space Land, the Snifit Patrol's speed trap set on both roads, so a ? space's police chase has both cruisers on the board. |
| `COMBINED_BOARD_STARS=1` | On Eternal Star, six Stars are won already, all but the first's: with `COMBINED_BOARD_START=85` and `COMBINED_BOARD_COINS=1` the first duel won is the seventh, and brings all seven back. |
| `COMBINED_MP1_OPTIONS=<names>` | The party's MP1 options, on any board, over the setup's rows, names among `event`, `speed`, `slow`, `warp`, `plus`, `minus`, `duels` (on any turn), on an MP1 or MP2 board `gameguy` and, on an MP1 board, `items`, `shop` and `battle`, separated by spaces (`-event` turns the Event Block off, `-items` the items, `shop` the item shops on, `battle` the battle spaces). |
| `COMBINED_EVENT_BLOCK=koopa` | The Event Block found at every landing, where the options have it, with that outcome: `koopa`, `boo` or `bowser`. |
| `COMBINED_BACKDROPS=<n>,<n>` | The Event Block's scenes on an MP2 or MP3 board with those of that game's backgrounds behind them, one after another. |
| `COMBINED_MP3_LAST5=1` | MP3's own Last 5 Turns (the Millennium Star's or Bowser's scene) on an MP2 board, not MP2's (Last 5 Turns, above). |
| `COMBINED_MP1_LAST5=1` | On an MP1 board, always MP1's own Last 5 Turns (Koopa Troopa's); `0` always MP3's (Last 5 Turns, above). |
| `COMBINED_NO_BANK_SCENE=1` | A party's coins told of in a window over the Results, not seen going into the coin bank (The coin bank's scene, above). |
| `COMBINED_SPECIAL_BANK=<n>` | That special bank in use, bought or not: 0 the Lucky Box, 1 the Casino Box, 2 the Player Bank, 3 the Winner Bank. |
| `COMBINED_MP3_ENDING=1` | MP3's own party end (its Bonus Stars and "YOU ARE THE WINNER") on every board, not the guest game's (The party's end, above). |
| `COMBINED_MP1_BLOCK=plus` | Every turn's plain roll that block, where the options have it: `plus`, `minus`, `speed`, `slow` or `warp`. |
| `COMBINED_BOARD_TRACE=1` | A line with the time for each of MP2's or MP1's sounds a guest board's event plays (`combined_board_sound`), and `combined_board_trace` lines on stderr (14 an MP2 board's Skeleton Key gates: as they're made their model and whether each was, then as one opens or shuts its space, the gate, 1 opened or 0 shut; 27 an MP1 ! or Bowser space, 29 a board's own event's step (on Peach's Birthday Cake, a Piranha Plant robbing in MP1: its space, what MP1's scene returned, the owner), 30 the
Event Block hidden, 31 found, 32 a dice block rolled, 33 done, 34 the Event Block's Boo where MP1's own can't play, MP3's stand-in: player, rival, coins; 36 an MP1 dice block made:
the player, its MP1 kind (0 plain, 1 Plus, 2 Minus, 3 Speed, 4 Slow, 5 Warp); 37 a planting in MP1: its space, what
MP1's scene returned, the pot; on an MP2 board 35 its item shop: the shop, who keeps it (1 the Koopa, 2 Baby Bowser), the coins after; 36 its Baby Bowser made at his place (Baby Bowser, above), 37 its Boo event: his place, the player's space, the coins, then 38 as it ends: the choice (0 coins, 1 a Star, 2 declined, -1 none), the rival (-1 none), the coins or Star taken (-2 none); 39 its Koopa Bank (`mp2_bank_event`): the player, the space, the bank's coins; 40 a scene in `guest_scene`; on Pirate Land 41 a Thwomp: its fork, the coins asked, the player's coins, then its fork, the answer (0 paid), the toll, and its space, -1 and whether it stood when it goes; 42 Sushi's ride: its space, the ride times 1000 plus the fee, the distance to its shore, then the space it put the player on; 43 a cannon: which, the players hit, the start; 44 a ? space: the space, the board's own it plays, the player; on an MP2 board 45 the fake Toad (Multiplying Toads, above); 46 an MP1 Boo place; 47 an MP1 board's Koopa at the start, 48 its Bowser's visit, 49 its Boo Bell: A board's own scenes, above; on Space Land 51 the countdown passed: its space, the passes left to fire (0: it fires), the player; 52 the beam: the players hit and those there without coins, then the players hit and the coins after; 53 the Patrol: its space, its trap, the coins, then its space, its trap, the answer; 54 the police car: the space landed on, the route (the road times 2 plus its trap), the player, then where it let the riders off, the riders, the trap; 55 a rider picked up: the player, the space, the step; 56 the hub's fork: its space, the way taken, the computer's way; on Mystery Land 57 a warp: the space it leaves, the zone, its warp space, then the space landed on, its path and place, then where that is a blue or red one, which MP2 pays as landed on, the space, the coins and the player's coins after; 58 the curse: the shrine, the players cursed already (a bit each), the coins, then the shrine, the answer, the target (-1 none); 59 a cursed player's turn start: the player, the cursed players; 60 the UFO: the relic, the coins, then the relic, the space it set them down on and whether the ride went wrong, then that space, the flight's frames and the same; on Horror Land 61 the time turning: its space (-3 at a round's end), the time before, the time after (the space's time alone when nothing turns); 62 a Whomp: its fork, the way blocked, its two ways (the first times 65536 plus the second), then its fork, the answer (0 paid), the coins after; 63 a Whomp moved by a pass: its space, the Whomp, the Whomps' byte after; 64 Mr. I: its space, the coins, the fee, then its space, the space it set the player down on, the space they are on; 65 the Mansion: its door, whether it is night, the coins, then its door, the answer, the time after; 66 the dance: its space, the coins, then its space, the answer, the time after; 67 Big Boo: his statue, whether it is night, the coins, then his statue, the choice (0 coins, 1 Stars, -1 none), the coins or Stars taken; 68 a Boo space without the Boo: its space, whether it is night, 0 from MP3's Boo event, 1 from MP2's hint; 69 a ? space: its space, the time, the player; on Luigi's Engine Room 70 the doors turned over: why (0 the round's start, 1 a ? space, 2 paid), the colour shut, the space; 71 a door way: space, colour shut, path (-2 picked); 72 the pipe: space, player, where it comes up; 73 a door switch: space, coins, answer; 74 the steam: space, player, where it lands; on Mario's Rainbow Castle 75 the castle's top: its space, Bowser there (1) or Toad (0), the coins, then the same after the visit; 76 Toad and Bowser trading places: its space, Bowser there before, how it is shown (1 drawn on the board, 2 MP1's scene 0x56, 0 after Bowser's visit); on Bowser's Magma Mountain 80 a ?
space: its space, the player, the eruption's byte (16); 78 an eruption's red flash: its sprite group (-1, MP1's
picture not read), its sprite; 81 the eruption: the lander, the byte after, the camera's zoom on the volcano in thousandths (1000); 82 its turn
counted down: the player, the byte after; 83 a roulette fork: its space, the way (0 or 1), what MP1's roulette
returned (0x800 won, 0 not played); 84 the road roulette: its space, the way (1 the other, 0 the Bowser Course), what
MP1's returned; on Eternal Star 85 a Star: its space, the player, the Stars won times 65536 plus the coins, then its
space, what MP1's scene returned, the Stars won times 65536 plus 256 and the Stars gained; 86 a warp: its space, the
layout, the path it sends the player to; 87 Bowser's visit: the space after, the layout before, the layout after; 88 a
? space: its space before the move, the player, 0, then its space after it, the player, what MP1's scene returned; 89 a fork: its space, the fork, the way picked; on Bowser Land 90 a pipe: its ? space, the pipe (-1 a test's), where it sends the
player, then the space they are on, its path and place; 91 an office: its space, the signs' byte, the rounds to the
parade plus 256 for Bowser, then its space, the signs' byte, the answer (0 changed, -1 none asked); 92 the bank: its
space, the debt, landed (1) plus 2 for Bowser, then its space, the debt after, the coins paid (less than 0, given); 93
Bowser's Item Shop: its space, the item, the coins plus 4096 for Bowser, then its line, the item given (-1 none), the
coins paid; 94 the show: its space, its entrance's place (-1 none), its yard's (-1 none), then where the walk ended,
the last space, the player; 95 the parade: its route (0 to 4), each player's place on it (a byte each, 0xFF none),
the signs' byte plus 256 on the last turn plus 4096 times the line-up (a round's start without it: -1, the rounds left,
the turn); 96 a runner: as the lead reaches them, the player, their space, -1; once set down, the player, the coins
paid, the space); on every MP1 board 97 its setup's figures: Koopa made, Bowser made, the
Boos made; on Luigi's Engine Room 98 its warp pipes made; on an MP2 board 100 a portrait made 8-bit (Portraits, above): its
pixels, its colours, and how many of each colour's lowest bits it dropped to fit 256); on an MP1 board 101 a walking step: its space, the next, MP3's frames times 1000 plus the frames it takes; on Pirate Land 102 a cannon's burst: the player hit, its sprite's group and sprite, -1 without the picture; on an MP2 board 103 Baby Bowser's event (Baby Bowser, above): his place, the roll (-1 none), what he did (0 nothing, 1 gave, 2 took, 3 the Bowser Suit's)); on an MP2 board 104 its Star's show (The Star's show, above): the message, the Star's place, then the fake Toad's place times 2 plus 1 if the camera goes to it first, or Baby Bowser's place with no fake Toad out); 105 Mr. I's roll (`hl_mri_roll`): the frames till he was at the other place, till the camera was back on the player, and in all; 106 the parade's title (`bl_title`): its sprite group and sprite (-1, none: its picture not found), and 0; 107 a reversed walk's next space (A reversed walk, above): the space, the event (1 arriving, 8 going on) times 16 plus the spaces found before it (0 none: the way forward), the next space.; 108 a path's end joined to the path it is partway along (Paths, above): its last space, the path joined, the place on it.; on an MP1 board 109 a step that is a jump: its space, the next, MP3's frames times 1000 plus the frames it takes.; on Horror Land 110 the time's medallion as the time changes: the time (byte 12), the sprite's group (-1: its picture not found), 1 if shown (the panels not hidden).; on an MP2 board 112 its background's next bank (Background animations, above): the bank (0 the picture's own), the holds (0), 1 if shown again after the Board view, else 0; 113 an event holding the banks (1) or letting them go (0): that, the holds now, and 0; 114 a landmark arrow turned (The landmark arrows, above): its space, the space's type (13), the way to its landmark in degrees; 116 a computer's way at one of MP1's own forks (Paths, above): the space, the player, the path; 117 a computer asked about an item by where the Star is (A computer player's items, above): the tree's low half, the player, the spaces to the Star; on an MP1 board 120 its Star's show (MP1's Star show, above): the first page's message, the Star's place, 1 if the guide's hop was read; on every board the Bomb's Bowser: 123 his walk's start: his space, his steps, MP3's board; 124 his own way on (`combined_bowser_way`): his space, how (1 on, 2 back along the path, 3 as he was, 4 put down there), the path times 256 plus the place on it; 125 his walk's end: his space, the steps left, the spaces left of the most he may pass; 126, with `COMBINED_BOMB_WALK`, a space passed: it, its path times 256 plus its place, the steps left; on an MP1 board 127 a ? space's event over (`mp1_happening_end`): the space landed on, the space the lander is on now, its type. |

A run with the same switches plays the same way every time: the same rolls, the same choices. To see an event, start
the players where it has to happen. For example, `COMBINED_BOARD_START=54` with `COMBINED_BOARD_HAPPEN=1` leaves the
waiting players on space 53, on the track of Western Land's first station, for the happening's train to knock off. On
DK's Jungle Adventure, `COMBINED_BOARD_START=116` with `COMBINED_BOARD_COINS=1` brings the players to the first Whomp. `COMBINED_BOARD_START=54` with `COMBINED_BOARD_HAPPEN=1` leaves the waiting players on 55, on the boulder's path, and
the first player's landing on a ? space (47) sends it. `COMBINED_BOARD_START=33` leaves them on 34, which it reaches in its last
stretch, after the bounce.
On Peach's Birthday Cake, `COMBINED_BOARD_START=12` with `COMBINED_BOARD_COINS=1` brings them among the plants' spaces
with the coins to plant, `COMBINED_BOARD_START=81` to the lottery and `COMBINED_BOARD_START=80` to the star. On Yoshi's Tropical Island,
`COMBINED_BOARD_START=72` brings them to the first Thwomp, and `COMBINED_BOARD_HAPPEN=1` swaps Toad and Bowser at a
test's ? space. On Pirate Land, `COMBINED_BOARD_START=120` with `COMBINED_BOARD_COINS=1` brings them to its first Thwomp, and with `COMBINED_BOARD_HAPPEN=1` a test's ? space plays the nearest of the board's own: `COMBINED_BOARD_START=1` Sushi's ride from space 3 and then the first cannon, `COMBINED_BOARD_START=29` the ride from 29, `COMBINED_BOARD_START=25` the second cannon. On Wario's Battle Canyon, `COMBINED_BOARD_START=101` brings them to the first cannon (with `COMBINED_BOARD_HAPPEN=1`, the ? space at 41 past its landing swaps the targets), `94` to Bowser's, and `89` with `COMBINED_BOARD_COINS=1` to the Fly Guy. On Space Land, `COMBINED_BOARD_START=69` with `COMBINED_BOARD_COINS=1` also starts the beam's countdown at 1 (a test's start there only), and puts the other players on space 68, on its path, so the first player past space 69 fires it at them; `COMBINED_BOARD_START=7` with `COMBINED_BOARD_COINS=1` brings them to the first Patrol, `COMBINED_BOARD_START=120` to the hub's fork and `COMBINED_BOARD_START=4` with `COMBINED_BOARD_KEY=1` to the first gate. On Mystery Land, `COMBINED_BOARD_START=105` with `COMBINED_BOARD_COINS=1` brings them to the first shrine's curse, `COMBINED_BOARD_START=103` with `COMBINED_BOARD_COINS=1` to the first relic's UFO, `COMBINED_BOARD_START=107` with `COMBINED_BOARD_KEY=1` to the first gate, and with `COMBINED_BOARD_HAPPEN=1` a test's ? space plays the nearest zone's warp. On Luigi's Engine Room, `COMBINED_BOARD_START=113` with
`COMBINED_BOARD_COINS=1` brings them to a door switch, `COMBINED_BOARD_START=99` to the pipe, `COMBINED_BOARD_START=103`
to the doors' forks, and `COMBINED_BOARD_START=61` with `COMBINED_BOARD_HAPPEN=1` among the steam's ? spaces. On
Bowser's Magma Mountain, `COMBINED_BOARD_START=1` with `COMBINED_BOARD_HAPPEN=1` brings them to a ? space's eruption,
`COMBINED_BOARD_START=73` (or 75, 77) with `COMBINED_BOARD_COINS=1` to a roulette fork, `COMBINED_BOARD_START=81` to the
road roulette and `COMBINED_BOARD_START=71` to Bowser's visit. On Eternal Star, `COMBINED_BOARD_START=85` with
`COMBINED_BOARD_COINS=1` brings them to the first Star, `COMBINED_BOARD_START=66` to a warp, `COMBINED_BOARD_START=87`
to Bowser's visit, `COMBINED_BOARD_START=89` to a fork and `COMBINED_BOARD_START=42` with `COMBINED_BOARD_HAPPEN=1`
to a ? space. On Mario's Rainbow Castle, `COMBINED_BOARD_START=60` with `COMBINED_BOARD_COINS=1` brings them to the castle's top, where the first to buy the Star leaves Bowser for the next, and `COMBINED_BOARD_START=50` with `COMBINED_BOARD_HAPPEN=1` swaps Toad and Bowser at the ? space at 50; Lakitu's ride down from the top (traced as 111 each frame) passes Koopa at the start (63). On Bowser Land, `COMBINED_BOARD_START=130` with `COMBINED_BOARD_COINS=1` brings them to the first Parade Planning Office, `COMBINED_BOARD_START=131` to a shop, `COMBINED_BOARD_START=44` to the Bowser Bank and `COMBINED_BOARD_START=9` to the show's yard, and `COMBINED_BOARD_START=39` with `COMBINED_BOARD_PARADE=1` puts them on the parade's route at its start. The bank's debt is MP3's `GwSystem.bank_coins`, the top half of the word at 0x800CD0B4: a frame dump's plan line `poke 0x800CD0B4 [0x800CD0B4]+0xF0000` after the board has loaded owes it 15, so a landing on it pays. The board's load names its Boos', banks' and shops' spaces on
stderr: `COMBINED_BOARD_START=175` with `COMBINED_BOARD_COINS=1` brings Western Land's players to its first Boo.
In MP2's Chance Time a human player walks under the blocks with the stick and hits them in any order, so a test's
keys must walk both ways (the keyboard's stick is WASD): A alone stops the first block and leaves the others spinning.
MP1's scenes on an MP1 board are tested the same way: `COMBINED_BOARD_START=52` with `COMBINED_BOARD_HAPPEN=1` on
DK's Jungle Adventure for its Bowser space, `COMBINED_BOARD_START=51` with `COMBINED_BOARD_HAPPEN=1` on Peach's Birthday
Cake for its Chance Time (its ! spaces are 31 and 51, and from 31 computer players land on the plant's ? spaces instead; Yoshi's Tropical Island's 14 and 45; DK's has none),
`COMBINED_BOARD_START=10` on DK's for its Boo, and `COMBINED_EVENT_BLOCK` for the Event Block's three. Koopa at the
start is passed from `COMBINED_BOARD_START=121` on DK's, `COMBINED_BOARD_START=84` on Peach's and `COMBINED_BOARD_START=71`
on Yoshi's, `COMBINED_BOARD_START=88` on Wario's, `COMBINED_BOARD_START=94` on Luigi's and `COMBINED_BOARD_START=72` on
Magma Mountain's, and Bowser's visit from `COMBINED_BOARD_START=130` on DK's,
`COMBINED_BOARD_START=85` on Peach's (the lottery's detour), `COMBINED_BOARD_START=74` on Yoshi's (the island the star
isn't on at the start), `COMBINED_BOARD_START=94` on Wario's (Bowser's cannon), `COMBINED_BOARD_START=96` on Luigi's and `COMBINED_BOARD_START=50` with `COMBINED_BOARD_HAPPEN=1` on Mario's (the swap leaves Bowser at the top). A test gives the CPU players a Boo Bell by
writing 11 (MP3's Boo Bell) into their first item slot once the board is up (`GwPlayer[i]` at 0x800D1108 + i * 0x38,
its items at 0x18). A plan waits for
MP1's scene by its overlay at 0x800F09F4 (0x44 Toad's Star, 0x01 Chance Time, 0x46 the Bowser space, 0x65 Boo, 0x60 Koopa, 0x45 Bowser,
0x5F Koopa at the start, 0x48, 0x49, 0x4F, 0x53, 0x54, 0x5B and 0x57 Bowser's visits on DK's, Peach's, Yoshi's, Wario's, Luigi's,
Magma Mountain's and Mario's boards, 0x59 and 0x5A Magma Mountain's roulettes, 0x50, 0x51 and 0x52 Wario's first
firing, swap and Fly Guy, 0x62 the party's opening; MP2's opening is 0x55 and its Chance Time 0x34, at MP2's 0x800FA63C);
Bowser's minigame stops at its explanation (0x6F) for Start twice, and MP1's Chance Time blocks, as MP2's, are hit by
walking under them. The party's setup asks its options after Bonus: the plan steps down to OK and
presses A (`docs/menus.md`). The setup's mode, the low half of the word at 0x8011A880, is 7 while Bonus asks and 0 once
it is answered, when the options' rows come up: a plan waits for 7 and then 0 pressing A, then presses the stick down
(the keyboard's `s`, held 200 ms, half a second apart; the arrow keys don't move the rows' cursor) to OK, seven times on
MP2's and MP3's boards and nine on MP1's. A
on a row turns its option on or off, so A pressed on through the rows never leaves them. And a frame dump's `--env`
takes its variables comma-separated.

A plan reaches a guest board from boot by MP3's overlay, the word at 0x800CE200: Start through the opening story
(0x7A) to the title (0x79), A to the Party Mode hub (0x77), A four times through the Millennium Star's greeting, the
stick left to Battle Royale (the hub's glove at 0x8010F730 goes from 0xAC, the middle, to 0x90; right, 0xAF, is the
duel), then A until the party's setup (0x78) and its rows (the half at 0x8011A880 is 7). Bonus wants A twice, an MP1
board's options the steps above, and A again until the board is up (0x48). The setup puts its own picks back over a
character written into `GwPlayer` before then (a human's Mario, then Luigi, Peach and Daisy), so a test sets
its players once the board is up: the byte at 3 is the character (6 Waluigi, 7 Daisy), the byte at 2 the controller,
and bit 24 of the word at 4 a computer player. A character written while the guest's opening plays is lost, and one
written once the turns run changes the HUD and the scenes but not the pieces on the board, so write it over and over
from the opening's end (stderr's "opening over") until the first turn. The Bowser Suit goes on the same way (the byte at
0x1B, `itemTurn`, 1), on the first to move alone: on the next player too, with no suit made for them, MP3 crashes as
their turn starts. A human needs a controller the plan presses: a test with more than one
gives them all controller 0, or the guest's opening waits for the others' dice forever. The opening's dice move the
players' whole records into their turn order, so the stderr lines' "player 1" is the first to move, whoever it was at
the setup. The board's song starts once the guest's opening is over, about a minute after the board is up (trace 99:
the song and what `HuAudSeqPlay` returned); what plays before it is the opening's own music.
