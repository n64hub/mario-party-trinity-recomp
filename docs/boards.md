# Boards from other games, played in MP3

The combined program plays MP2's boards (and, later, MP1's) as MP3 boards: MP3's party, items, characters and rules,
on the other game's map, spaces, paths, look and music, with the board's own events rebuilt as MP3 code. Western Land
is the first one done; this is how it is put together, for the boards after it.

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

### The guest ROM

MP2's ROM sits in MP3's cartridge space at 0x02000000, after MP3's own. MP3's own DMA, its file system decoder and its
background streaming then read MP2's files at MP2's address plus that offset. `combined_board_info` hands the patch
MP2's file system (0x0041DD30) and its backgrounds' (0x01164160) at their mapped addresses.

### A board's entry

Each guest board is one `BoardEntry` in `src/boards.cpp`, holding offsets into that board's overlay in the guest ROM.
They are the same ones Party Planner 64 reads.

| Field | Meaning |
|---|---|
| `overlay_rom`, `overlay_vram` | Where the board's overlay is in the ROM and where it runs. |
| `board_file`, `bg` | Its spaces' file (in MP2's directory 10) and its background. |
| `table_refs` | The `lui`/`addiu` pairs where the overlay loads its three event tables. |
| `stars_at`, `toads_at`, `boos_at`, `banks_at`, `bank_coins_at`, `shops_at` | Its star, Toad, Boo, bank and shop space lists, with their counts. |
| `star_fn`, `boo_fn`, `bank_fn`, `shop_fn` | The overlay's routines for those events. They are known by address and replaced with MP3's own. |
| `music` | MP2's sequence for the board. |
| `gate_fns`, `gate_shut`, `gate_open` | Skeleton Key gates: the routine, the path the gate shuts, the path through it. |

`read_events` walks the event tables and classifies each routine into a `GuestEvent`:

- `MERGE`: a path's end joining another, recognised by its 9-word shape.
- `SPLIT`: a fork, with its left and right path read from the routine.
- `STAR`, `BOO`, `BANK`, `SHOP`: by the routine addresses above.
- `GATE`: by `gate_fns`.
- `OWN`: anything else, the board's own event, with the routine's address in `fn`.

`combined_board_info` packs all of it into the patch's `GuestBoard`. The two structs' offsets have to match.

### The natives

They are declared in the patch as `__asm__(".globl name\n name = 0x8F000Fxx")` and defined `extern "C"` in
`src/boards.cpp`.

| Address | Native |
|---|---|
| 0x8F000F40 | `combined_board_guest()`: board select's pick for a new party, 1-based, 0 for MP3's own. |
| 0x8F000F44 | `combined_board_info(GuestBoard*, guest)`: a guest board's data. |
| 0x8F000F48 | `combined_board_trace(what, a, b, c)`: a line on stderr under `COMBINED_BOARD_TRACE=1`. |
| 0x8F000F4C | `combined_board_slot(game, slot, text)`: board select's board of a guest game in a slot, its text and its guest number. |
| 0x8F000F50 | `combined_board_pick(guest)`: board select's pick. |
| 0x8F000F88 | `combined_board_picture(game, slot, dst)`: that board's picture, as an MP3 sprite file. |
| 0x8F000F54 | `combined_board_message(id, text)`: an MP2 message as MP3's window draws it. |
| 0x8F000F5C | `combined_board_sound(fx)`: MP3's sound effect that plays MP2's effect fx, -1 if it isn't merged. |

0x8F000F58 is the roulette's test (`mp3-patches/roulette.c`); 0x8F000F60 to 0x8F000F7C are free. 0x8F000F80, 0x8F000F84
and 0x8F000F8C are the Mini-Game Room's (`docs/menus.md`).

## What the patch does with it

- **Spaces.** `MBMasuCreate` reads the guest's board file in place of the host's. Space types MP3 hasn't become blank
  ones (`guest_space_types`). MP3 places spaces at five times their file's coordinates and MP2 at once, so MP2
  distances are multiplied by five on a guest board (`WL_UNIT`).
- **Background.** The guest's background, through MP3's own streaming.
- **Camera clip.** MP2's backgrounds look from about five times as far as MP3's. At that distance a term of the board
  camera's projection overflows a matrix's 16.16, and every model in that camera draws nowhere. `guest_clip_set`
  halves the near distance.
- **Paths.** `MERGE` and `SPLIT` become MP3 events (`GuestMerge`, `GuestFork`). A computer player's fork choice takes
  the shorter way to the star.
- **Stars, Toads, Boos, bank, shop.** These use Chilly's routines at the guest's spaces. Its second Boo is made by
  `guest_boo2_create`.
- **Baby Bowser.** The Bowser Bomb's Bowser (`mp3-patches/bowser_bomb.c`) walks from Baby Bowser's space, which
  `combined_baby_bowser_space()` gives for every guest board alike. MP2 keeps Baby Bowser at one of Toad's places and
  moves him to Toad's last place each time a Star is bought, so his space is the Star space of the Star before the
  current one in the party's order (the order's last at the party's first Star). He isn't drawn on the board yet.
- **Gates.** `GuestGate` opens with a Skeleton Key.
- **Models.** The guest's own models load by MP2 data number. `func_8000B108_main` is patched so that a number with
  `GUEST_DATA` (0x40000000) set is read from the guest's file system. `guest_model(index)` reads MP2's board model
  table (MP2's `func_80043510`) for a board piece.
- **Music.** MP2's sequence for the board.
- **Sound effects.** MP3 plays effects from one bank. At the ROM's load, `merge_sfx` (`src/boards.cpp`) adds to it the
  MP2 effects listed in `guest_sounds`, with only the scripts they run and the sounds those name; the waves are read
  from MP2's ROM as they play. The bank's effect and sound sections are read into MP3's audio heap at boot, and only
  0x2BD0 bytes of its 512 KB are free then, so all of MP2's effects (about 165 KB) can't fit. The merge stays within
  `SFX_ROOM` (0x2000) and leaves MP3's bank alone, with a line on stderr, if the list would take more. An event plays
  MP2's effect with `guest_sound(fx)`, MP2's own number; a number that isn't listed plays nothing and says so on
  stderr. Each board adds the effects its events play to `guest_sounds`. Western Land's are 0x0C and 0x0D (the
  direction block's forward and back), which take 0x1EE bytes.
- **Portraits.** A board window shows MP2's speaker's portrait: the event passes the speaker number MP2's code passes
  (`wl_say(WL_STATION_SPEAKER, …)`), and `wl_window` reads that speaker's data number from MP2's portrait table
  (`GUEST_PORTRAITS`, ROM 0xCE798, laid out as MP3's `D_800A25D0_main`). It makes MP3's window for MP3's speaker 0,
  which sizes it for a portrait. The patch of window.c's `func_8005B7B8_main` then loads the guest's picture in its
  place while `guest_portrait` is set.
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
| `WipeCreateOut` / `WipeCreateIn(0, 16)` | Fades, as MP3's own events use them. |

MP2's text is read from its ROM at run time: `mp2_message` reads MP2's message table (0x1142DD0) and maps the few
bytes where the two games' window codes differ. A 0x11 in the text is MP3's insert 0, so the caller passes the player's
name. The speaker is MP2's own number for its portrait (Portraits, above); -1 shows none.

State a board keeps across turns goes in `GwSystem.boardData`. It is saved with the party and cleared at its start.
Chilly uses bytes 0 to 3; Western Land keeps its train's station in byte 16. Byte 17 is which board the party plays
(`GUEST_SAVE_BYTE`): `MB1_SaveInit` writes it at a new party's start (0x80 with the guest's number, 0x80 alone for
Chilly itself), and `guest_board()` plays the board it names, so a party resumed after the program restarts is on its
own board whatever board select or `COMBINED_BOARD` says. A 0 there (a party saved before it was kept) plays board
select's pick.

### Western Land

Its train stands at one of three stations. Each station's track is a path, the engine at its start, its car behind.

- **A station** (`WlStation`): asks the player to pay 5 coins and ride. The rider hits MP2's direction block
  (`wl_direction_block`): MP3's star block, made with MP2's model (`guest_block_create`) and hit as MP3's dice are. It
  goes back one time in six, as in MP2, and shows MP2's sign for the way over the player's head with MP2's sound for it.
  The train runs, knocks the players on its way back to the start, and the rider gets off at the next station. MP2's
  voices on the block (its 0x42 and 0xFC plus the character) aren't played.
- **The happening** (`wl_happening`): on a ? space, the train runs forward from its station.
- **The Hootenanny** (`WlHootenanny`): pay 20 coins; the players are gathered on the space.

## Board select

Board select has a page for each game, MP1's first, flipped with L and R, and a window over the picture naming the
page's game. It opens on the page and board last shown. Each page holds all of its game's boards: MP1's eight, MP2's six
and MP3's five, or six once Waluigi's Island is open. A guest board shows its own game's picture, name, difficulty and
story, read from that game's ROM:

- MP2's slots, in MP2's own order, are in `src/boards.cpp`'s `slots` table. Each has its MP2 message (name, difficulty
  and story, as MP2's board select shows them) and its picture (main file system dir 9, files 30-35: sprite files MP3
  reads as they are).
- MP1's are its messages 652-658 and 660 and its pictures (dir 9, files 17-24): each picture is a model file whose
  four 64x32 textures tile, 2x2, into one 128x64 picture.
- The names and difficulties are put in MP3's look: the name green and set off (`0x05 0x0F` ... `0x16 0x19`), the
  difficulty red. MP1's difficulty line, a fourth line MP3's window doesn't show, becomes its stars beside the name.
  In this font ';' is the star and '{' a colon.
- A guest's picture is scaled to MP3's picture height, and up to half as wide again.

A guest board with no `BoardEntry` yet is dimmed, makes the buzzer sound and can't be picked. Picking a guest board picks
the host for MP3 and tells the program the guest. The pages are Party mode only, and a game's page shows only with its
ROM; Duel keeps MP3's boards.

## Testing a board

Environment switches for a run, read in `src/boards.cpp`:

| Variable | Effect |
|---|---|
| `COMBINED_BOARD=mp2-western-land` | That guest board for every party (board select can't change it). |
| `COMBINED_BOARD_START=<space>` | Every player starts one space before that space. |
| `COMBINED_BOARD_KEY=1` | Everyone starts holding a Skeleton Key. |
| `COMBINED_BOARD_COINS=1` | Everyone starts with 40 coins. |
| `COMBINED_BOARD_HAPPEN=1` | The board's blue spaces become ? spaces. Their look stays blue. |
| `COMBINED_BOARD_BOMB=1` | The first player starts holding a Bowser Bomb, which goes off at the first round's end. |
| `COMBINED_BOARD_TRACE=1` | `combined_board_trace` lines on stderr. |

A run with the same switches plays the same way every time: the same rolls, the same choices. To see an event, start
the players where it has to happen. For example, `COMBINED_BOARD_START=54` with `COMBINED_BOARD_HAPPEN=1` leaves the
waiting players on space 53, on the track of Western Land's first station, for the happening's train to knock off.

## Not done yet

- Computer players' choices in the events are simpler than MP2's.
- Baby Bowser isn't drawn on the board (Bowser appears on his space when a Bomb goes off).
- MP2's other boards and MP1's boards each need their `BoardEntry`, their own events and their slot.
