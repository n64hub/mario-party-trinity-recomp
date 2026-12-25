# Mario Party Trinity: Recompiled

> **Made with AI.** Almost all of the code, documentation and tests in this repo were written by AI agents
> (Claude), directed and play-tested by people. None of it is offered to the upstream projects it builds on, which
> don't take AI-written code.

Every board and every minigame of Mario Party 1, 2 and 3, played as one game: a party starts in Mario Party 3 and
never looks like it leaves it. MP3 is the host: it runs the party, its characters and its rules. MP1 and MP2 come in
as guests in the same program and play their own minigames with their own code, so each one plays exactly as it did,
and the coins, places, items and winners go back to the MP3 board. Other games' boards are rebuilt in MP3: MP2's as
MP3 boards on MP3's rules, MP1's as they played in MP1, with MP3's items added.

It is a native PC port, not an emulator, built from the three games' own static recompilations
([Mario Party](https://github.com/n64hub/mario-party-recomp),
[Mario Party 2](https://github.com/n64hub/mario-party-2-recomp) and
[Mario Party 3](https://github.com/n64hub/mario-party-3-recomp)), each at its own pin. The repo and its releases hold
no ROM and nothing made from one: you supply your own three.

## Getting it

Releases for Windows (a zip: unzip it and run `MarioPartyTrinityRecompiled.exe` from that folder) and Linux on x86-64
(a `.tar.gz`: extract it and run `MarioPartyTrinityRecompiled` in that folder) are on the
[Releases page](https://github.com/n64hub/mario-party-trinity-recomp/releases). The Linux build needs glibc 2.35 or
newer (Ubuntu 22.04, Debian 12 or later), a Vulkan driver, and GTK 3 and FreeType, which desktop distributions have;
it brings its own SDL2.

## The ROMs

All three games are needed, each the USA release as a 32 MiB ROM. Other regions are not supported.

| Game | SHA-1 of the `.z64` |
|---|---|
| Mario Party | `1159bd56730094bfc71be30113e1cfc8bacf34f3` |
| Mario Party 2 | `166eda1c05670d337e2c3f15a5db528ae1e5d6e3` |
| Mario Party 3 | `6beb80ff822b96bcf85dcdb512e8b2b7969d8259` |

The first start asks for them, in any order, and keeps them: a later start asks for nothing.

## What works

- **MP2's minigames in an MP3 party.** All six of MP3's roulettes (free-for-all, 1 vs 3, 2 vs 2, Item, Battle and
  Duel) draw from MP3's and MP2's minigames of their kind, each shown by its own name. An MP2 one the roulette lands
  on is played in MP2, with MP3's players, and what it pays (coins, the Battle's pot, an item, the Duel's stakes)
  goes back to the board. MP2's picks count in MP3's rule against repeating a recent minigame. A Daisy or Waluigi
  player plays an MP2 minigame as an MP2 character nobody else in the party is, is heard there with their own MP3
  voice, and the minigame says their own name where it names a player: its text (who won), the names some
  minigames draw as pictures (Slot Car Derby's and Deep Sea Salvage's corners), and Bowser's Chance Time.
- **MP1's minigames in an MP3 party.** MP1 boots with the others and parks. MP3's free-for-all, 1 vs 3
  and 2 vs 2 roulettes also draw MP1's minigames of their kind, each shown by its own name: one they land on is played
  in MP1, with MP3's players, its coins going back to the board, and counts against repeats as MP3's own do. The 18
  MP1 minigames MP2 remade (Bumper Balls, Face Lift, Bobsled Run...) are in twice, MP1's version and MP2's, each of
  its own game's kind, played in its own game and counted against repeats on its own. MP1's 14 1-player minigames
  (Memory Match, Pipe Maze, Bumper Ball Maze...) are in MP3's Item roulette: the player on the Item space plays alone
  for MP1's coins (won or lost) in place of an item.
- **Each minigame in the roulettes marked with its game's logo** (MP1's, MP2's or MP3's) at the right of its name,
  as the list opens, spins and lands. The logos are read from the games' own ROMs as the program runs (`src/logos.cpp`).
- **MP2's Bowser Bomb as an MP3 item**, an Item minigame's prize: held in a slot with its icon, never used from the
  item menu (which says why) nor by a computer player. At the round's end, on a board with Baby Bowser, Bowser comes
  from his space, rolls three dice and takes every coin of each player he passes. MP1's and MP3's boards have no Baby
  Bowser, so there Bowser hosts his own Chance Time instead: MP2's scene, played in MP2 as its minigames are, the
  Bomb's holder on the space, and the coins and Stars his blocks move go back to the board.
- **MP2's and MP1's minigames in MP3's Mini-Game Room.** Each of Toad's shelves pages with L and R, from MP3's books
  to MP2's and MP1's minigames of its kind, a strip of the games' logo tabs naming the page (its game's lit, the pages
  either side dim, a dot for each of a game's pages); Toad's counts include them. A guest's
  minigame opens there once it has come up in a party, and plays in its own game with the room's players and teams,
  its rules shown or skipped as picked, then back to the shelf. The guests' minigames that keep a record in their own
  game (a best time or distance) keep it here too, from a party or the room, and show it in their books.
- **Board select with every board.** L and R flip between a page for each game: MP1's eight boards, MP2's six and
  MP3's own, named by the same strip of logo tabs and coloured as its game (MP1's orange, MP2's green, MP3's blue), each
  board with its own game's picture, name, difficulty and story read from that game's ROM. A board not rebuilt in MP3 yet is dimmed and can't be picked. Duel's board
  select stays MP3's.
- **The combined game's own title**: MP3's title screen with MP3's MARIO PARTY lettering, a red, green and blue
  1 2 3 in place of its 3 and a TRINITY ribbon, made from MP3's own logo as the program runs.
- **Online play across the games**: the launcher's Online option (shown with `MPNET_ONLINE=1` for now, as in each
  game) plays a party over the network, its MP2 and MP1 minigames and boards too, every player switching game on the
  same frame.
- **Windows and Linux builds** of the one program, with all three games in each (below).
- **Daisy and Waluigi in the guests, worked out**: MP1, MP2 and MP3 share their model and motion formats, so MP3's
  Daisy can play a guest minigame with Peach's motions and Waluigi with Luigi's (`docs/characters.md`).
- **MP2's Western Land as an MP3 board**, picked from board select's MP2 page. Western Land plays on MP3's rules with its own map, spaces, paths, look and music, all read from MP2's ROM.
  Its train is rebuilt as MP3 code: the stations' rides, the happening's run and the Hootenanny, with MP2's own text
  (`docs/boards.md`). Its ! space plays MP2's Chance Time and its Bowser space MP2's Bowser, each in MP2's own code,
  and its Boo and duels speak MP2's lines.
- **MP2's Pirate Land as an MP3 board**, picked from board select's MP2 page, read from MP2's ROM as Western Land is.
  Its Thwomps and their tolls, Sushi's ride across the sea and the pirates' cannons are rebuilt as MP3 code with MP2's
  own text, portraits and sounds.
- **MP2's Space Land as an MP3 board**, picked from board select's MP2 page, read from MP2's ROM as Western Land is.
  Its Bowser Coin Beam and its countdown, the Snifit Patrol's speed traps, the police car's rides and the hub's
  four-way fork are rebuilt as MP3 code with MP2's own text, portraits and sounds.
- **MP2's Mystery Land as an MP3 board**, picked from board select's MP2 page, read from MP2's ROM as Western Land is.
  Its zones' warps, the shrines' Slow Curse and the relics' UFO rides are rebuilt as MP3 code with MP2's own text,
  portraits and sounds.
- **MP2's Horror Land as an MP3 board**, picked from board select's MP2 page, read from MP2's ROM as Western Land is.
  Its day and night, the Whomps who block its forks by day, Mr. I's flights, the Mansion's lamp, the graveyard's
  dance and Big Boo are rebuilt as MP3 code with MP2's own text, portraits and sounds.
- **MP2's Bowser Land as an MP3 board**, picked from board select's MP2 page, read from MP2's ROM as Western Land is.
  Bowser's Parade every fifth round, the Parade Planning Offices' signs that route it, the Bowser Bank's loans and
  debts, Bowser's Item Shop, the show's barker and its ? spaces' pipes are rebuilt as MP3 code with MP2's own text,
  portraits and sounds; a player in the Bowser Suit is served as Bowser.
- **MP1's DK's Jungle Adventure as an MP3 board**, picked from board select's MP1 page. It plays as in MP1, on its own map, spaces, paths and background, read from MP1's ROM, with its
  Whomps, coin gates and boulder rebuilt as MP3 code with MP1's text. Its Mushroom spaces give MP3's Mushroom or Poison
  Mushroom item and its Mini-Game spaces play MP3's Item roulette. Its Boo (MP3's Boo Bell too), Bowser space, Koopa at
  the start and Bowser's visit are MP1's own scenes, played in MP1. It plays its own MP1 song; its spaces' own look is to come.
- **MP1's Wario's Battle Canyon as an MP3 board**, picked from board select's MP1 page, read from MP1's ROM as DK's
  Jungle Adventure is. Its cannons between the plateaus (the player picks where to land), Bowser's cannon, the Fly
  Guy's rides for 10 coins and its ? spaces' swap of the cannons' targets are rebuilt as MP3 code with MP1's text.
  Its Chance Time and Bowser spaces, its Boo, its Koopa at the start and the fare Bowser takes at his cannon are
  MP1's own scenes, played in MP1.
- **MP1's Luigi's Engine Room as an MP3 board**, picked from board select's MP1 page, read from MP1's ROM as DK's
  Jungle Adventure is. Its red and blue doors, turned over at each round's start, by its ? spaces and at its door
  switches for 20 coins, the ways they open and shut, its pipe and its steam are rebuilt as MP3 code with MP1's text.
  Its Chance Time and Bowser spaces, its Boo, its Koopa at the start and Bowser's visit are MP1's own scenes, played
  in MP1.
- **MP1's Bowser's Magma Mountain as an MP3 board**, picked from board select's MP1 page, read from MP1's ROM as DK's
  Jungle Adventure is. Its eruption, which turns the blue spaces red for two of the lander's turns, is rebuilt as MP3
  code with MP1's text; its roulettes (the shortcuts for 10 coins and the road to the Bowser Course), its Chance Time
  and Bowser spaces, its Boo, its Koopa at the start and Bowser's Roulette of Fate are MP1's own scenes, played in MP1.
- **MP1's Mario's Rainbow Castle as an MP3 board**, picked from board select's MP1 page, read from MP1's ROM as DK's
  Jungle Adventure is. Its castle's top, where Toad sells the Star (MP3's star event) or Bowser visits before they trade
  places and Lakitu carries the player down, and its ? spaces' swap of Toad and Bowser are rebuilt as MP3 code. Its
  Chance Time, its Boo, its Koopa at the start and Bowser's visit at the top are MP1's own scenes, played
  in MP1.
- **MP1's Eternal Star as an MP3 board**, picked from board select's MP1 page, read from MP1's ROM as DK's Jungle
  Adventure is. Its seven Stars, each with its keeper, its warps and their three layouts, its forks and its ? spaces,
  which send everyone back to the start, are rebuilt as MP3 code; the keepers' dice duels, Bowser's visit (which
  changes the layout), the ? spaces' show, its Bowser spaces and its Boo are MP1's own scenes, played in MP1.

## Coming

In no set order, and without dates:

- Daisy and Waluigi as themselves in MP1's and MP2's minigames: model, motions, face, and MP1's voices and names.
- The guests' minigames in MP3's other minigame modes.
- The game's own look, once the rest is in.

## Docs

- `docs/decisions.md`: the design decisions, one a line, with what is not built yet and the open questions. A
  change that makes a design call adds it there.
- `docs/boards.md`: how another game's board is rebuilt in MP3, and how to test one.
- `docs/menus.md`: MP3's menus and how they grow to hold every board and minigame.
- `docs/characters.md`: Daisy and Waluigi in the guest games.

## Building and running

No ROM, nor anything made from one, is kept here or goes into git. Bring your own (US) and put them at
`lib/mario-party-3-recomp/roms/marioparty3.us.z64`, `lib/mario-party-2-recomp/roms/marioparty2.us.z64` and
`lib/mario-party-recomp/roms/marioparty.us.z64`, or under the same names in `roms/` (the builds link them over).
Clone with the games' recomps:

    git clone --recursive https://github.com/n64hub/mario-party-trinity-recomp

The program is `MarioPartyTrinityRecompiled` (`.exe` on Windows), titled Mario Party Trinity: Recompiled. Its first
start asks for the three games' US ROMs (`.z64`, or a byteswapped `.v64`/`.n64`), in any order and one or several at
a time: its launcher has a row for each, says what a file it refuses is, and offers Start Game once all three are in.
It keeps them, with its settings and saves, in a folder of its own, `%LOCALAPPDATA%\MarioPartyTrinityRecompiled` on
Windows and `~/.config/MarioPartyTrinityRecompiled` on Linux (or beside it, with a `portable.txt` there), apart from a
Mario Party 3: Recompiled install's: nothing is copied from that one. A later start asks for nothing. The name is set
in one place, `cmake/inject.cmake`. `COMBINED_MP2_ROM` and `COMBINED_MP1_ROM`, set to a ROM's path, are read over the
stored MP2 and MP1 ones (as is `marioparty2.us.z64` or `marioparty.us.z64` in the directory it is run from when none
is stored). `COMBINED_MP2=0` plays MP3's minigames alone, `COMBINED_MP2=2` MP2's alone, `COMBINED_MP1=0`
leaves MP1 out, and `COMBINED_MP1=2` with `COMBINED_MP2=0` MP1's alone where it has them (for testing).

### Linux

    tools/build.sh

Run it in MP3's Linux build image (`lib/mario-party-3-recomp/tools/docker/Dockerfile.linux`), from the
repository's root. The program and what it reads beside it are staged in `build/stage`.

### Windows

    tools/build_windows.sh [<jobs>]

Cross-built on Linux with clang-cl and lld-link, in the Windows image the games' own Windows builds are made in
(the one with `xwin-build`), from the repository's root. The program and its DLLs are staged in `build/windows`.

### Releases

    tools/release.sh windows | linux | boot windows | publish [--prerelease]

Each release is a GitHub release with both builds, tagged `v<version>` (`COMBINED_VERSION` in
`cmake/inject.cmake`, which the launcher shows) and its notes in `releases/`. The script's header says how.

## How it's built

- `lib/mario-party-3-recomp`, `lib/mario-party-2-recomp`, `lib/mario-party-recomp`: the games' own recomps,
  unchanged, at their own pins. All three pin the same N64ModernRuntime, RT64 and RecompFrontend.
- `runtime-patches/slots.patch`: three game slots in MP3's N64ModernRuntime. One game runs while the others are parked
  with their threads waiting, and a switch (`recomp::slots::switch_to`) swaps their state: RDRAM, scheduler, timers,
  events, overlays, ROM, save and microcode. The switch takes a few milliseconds, inside a fade to black.
  `tools/apply_runtime_patches.sh` applies it.
- `src/combined.cpp`: where the games meet. MP2 boots once at MP3's first frame and MP1 at the next,
  and each parks before it shows anything. When an MP3 board leaves for a minigame of MP2's, it switches to MP2 (or
  MP1) with MP3's players, and takes the outcome back when the minigame ends. Values cross only here; its header lists
  what crosses for each kind of minigame.
- `mp3-patches/roulette.c`: MP3's roulettes with MP2's minigames in each pool, added to MP3's patches for this
  program only (`tools/mp3_patches.sh`).
- `mp3-patches/bowser_bomb.c`: the Bowser Bomb, MP3's item 20: the item menu, the status boxes' icons, the computer
  players' choice, and Bowser's walk at the round's end. Added to MP3's patches the same way.
- `mp3-patches/chance_time.c`: an MP2 board's Chance Time and Bowser space: MP3's screen fades out, `src/combined.cpp`
  plays the scene in MP2, and the coins and Stars it moved are given or taken by MP3's rules.
- `mp1-patches/panels.c` and `mp2-patches/panels.c`: MP3's status boxes, held items and all, in the scenes MP1 and MP2
  play for their own boards; `mp1-patches/boo.c`: the Boo Repellant in MP1's Boo's. Added to the two games' patches for
  this program only (`tools/guest_patches.sh`, `cmake/guest_natives.cmake`).
- `mp3-patches/boards.c` and `src/boards.cpp`: another game's board played in MP3, on Chilly Waters' overlay with its
  setup replaced. The program maps MP2's ROM into MP3's cartridge space and reads the board's data from its overlay;
  the patch builds the board from it and runs the board's own events, rebuilt as MP3 code (`docs/boards.md`).
- `mp3-patches/board_select.c`: MP3's board select, with a page for each game's boards (L and R).
- `mp3-patches/results.c`: the end-of-game Results' board thumbnail, a guest board's own in place of Chilly Waters'.
- `tools/build.sh`: MP2's game and MP1's are each linked into one object with their own names made local, so names
  two games have never meet.
- `tools/build_windows.sh` and `tools/coff_names.py`: Windows has no such partial link, so every name MP2 defines is
  renamed `mp2_<name>` in all of MP2's objects instead (MP1's `mp1_<name>`), and each game's objects are linked in
  its own order.
- `src/online.cpp`: online play, one match on MP3's netplay whichever game is playing. The guests' own netplay is left
  out of the build (`tools/netplay_layout.sh` checks the three engines agree on its hooks), and the match checker takes
  each game's own noise list as it plays.
- `src/start_watch.cpp`: a start stuck for 30 seconds writes where every thread is into the config folder, beside the
  crash reports (Windows).
- `tools/mainfs.py`: reads the data file system of any of the three games' ROMs.

## Thanks

Thanks to [clintosfan](https://github.com/clintosfan), who has played it build after build, reported what was off in
its boards and minigames, and sent fixes for some of it, and to [Fridolin86](https://github.com/Fridolin86), who works
on it too.

## License

GPL-3.0 (`LICENSE`), as the three recomps it is built from.
