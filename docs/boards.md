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
| `mp3-patches/board_select.c` | MP3's board select with R flipping its six slots between MP3's boards and MP2's. |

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
| 0x8F000F4C | `combined_board_slot(slot, text)`: board select's MP2 board in a slot, its text and its guest number. |
| 0x8F000F50 | `combined_board_pick(guest)`: board select's pick. |
| 0x8F000F54 | `combined_board_message(id, text)`: an MP2 message as MP3's window draws it. |

0x8F000F58 and up are free.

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
- **Gates.** `GuestGate` opens with a Skeleton Key.
- **Models.** The guest's own models load by MP2 data number. `func_8000B108_main` is patched so that a number with
  `GUEST_DATA` (0x40000000) set is read from the guest's file system. `guest_model(index)` reads MP2's board model
  table (MP2's `func_80043510`) for a board piece.
- **Music.** MP2's sequence for the board.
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
name. Where MP2 shows a speaker's portrait, -1 (none) is used for now.

State a board keeps across turns goes in `GwSystem.boardData`. It is saved with the party and cleared at its start.
Chilly uses bytes 0 to 3; Western Land keeps its train's station in byte 16. Byte 17 is which board the party plays
(`GUEST_SAVE_BYTE`): `MB1_SaveInit` writes it at a new party's start (0x80 with the guest's number, 0x80 alone for
Chilly itself), and `guest_board()` plays the board it names, so a party resumed after the program restarts is on its
own board whatever board select or `COMBINED_BOARD` says. A 0 there (a party saved before it was kept) plays board
select's pick.

### Western Land

Its train stands at one of three stations. Each station's track is a path, the engine at its start, its car behind.

- **A station** (`WlStation`): asks the player to pay 5 coins and ride. The direction is random for now; MP2 hits a
  block for it. The train runs, knocks the players on its way back to the start, and the rider gets off at the next
  station.
- **The happening** (`wl_happening`): on a ? space, the train runs forward from its station.
- **The Hootenanny** (`WlHootenanny`): pay 20 coins; the players are gathered on the space.

## Board select

R on board select flips all six slots between MP3's boards and MP2's, with the names and texts changing with it. MP2's
slots, in MP2's own order, are in `src/boards.cpp`'s `slots` table, each with its MP2 message: name, difficulty and story
as MP2's board select shows them. A board with no `BoardEntry` yet makes the buzzer sound and can't be picked. Picking
an MP2 board picks the host for MP3 and tells the program the guest. The R flip is Party mode only; Duel keeps MP3's
boards.

## Testing a board

Environment switches for a run, read in `src/boards.cpp`:

| Variable | Effect |
|---|---|
| `COMBINED_BOARD=mp2-western-land` | That guest board for every party (board select can't change it). |
| `COMBINED_BOARD_START=<space>` | Every player starts one space before that space. |
| `COMBINED_BOARD_KEY=1` | Everyone starts holding a Skeleton Key. |
| `COMBINED_BOARD_COINS=1` | Everyone starts with 40 coins. |
| `COMBINED_BOARD_HAPPEN=1` | The board's blue spaces become ? spaces. Their look stays blue. |
| `COMBINED_BOARD_TRACE=1` | `combined_board_trace` lines on stderr. |

A run with the same switches plays the same way every time: the same rolls, the same choices. To see an event, start
the players where it has to happen. For example, `COMBINED_BOARD_START=54` with `COMBINED_BOARD_HAPPEN=1` leaves the
waiting players on space 53, on the track of Western Land's first station, for the happening's train to knock off.

## Not done yet

- MP2's direction block for Western Land's train (a random direction stands in), and MP2's sound effects in the
  events.
- Speakers' portraits in the events' windows.
- A guest board's picture on board select (its slot's MP3 one is shown).
- Computer players' choices in the events are simpler than MP2's.
- MP2's other boards and MP1's boards each need their `BoardEntry`, their own events and their slot.
