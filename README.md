# Mario Party Trinity: Recompiled

**[Join us on Discord](https://discord.com/invite/cqWFz8DvQj)**

> **Made with AI.** Almost all of the code, documentation and tests in this repo were written by AI agents
> (Claude), directed and play-tested by people. None of it is offered to the upstream projects it builds on, which
> don't take AI-written code.

Every board and every minigame of Mario Party 1, 2 and 3, played as one game. Mario Party 3 (MP3) runs the party
from start to finish, with its characters, items and rules, and the boards and minigames of its two guests, Mario Party
(MP1) and Mario Party 2 (MP2), are part of it. The guests' minigames are not remade: MP1 and MP2 run in the same
program, unseen until one of theirs comes up, and play it with their own code.

It is a native PC port, not an emulator, built from the three games' own static recompilations
([Mario Party](https://github.com/n64hub/mario-party-recomp),
[Mario Party 2](https://github.com/n64hub/mario-party-2-recomp) and
[Mario Party 3](https://github.com/n64hub/mario-party-3-recomp)). The repo and its releases hold no ROM and nothing made
from one: you supply your own three.

## Getting it

It plays in the browser at [n64hub.com/mario-party-trinity](https://n64hub.com/mario-party-trinity/), in Chrome or Firefox with
WebGPU, with nothing to install: give it your three ROMs, which stay in your browser as your saves do. The page leaves out
mods and added characters ([docs/web.md](docs/web.md)).

To install it instead, releases are on the [Releases page](https://github.com/n64hub/mario-party-trinity-recomp/releases), each with what
changed in it:

- **Windows**: unzip the `.zip` and run `MarioPartyTrinityRecompiled.exe` from that folder. It needs a recent Visual
  C++ 2015-2022 redistributable (x64).
- **Linux (x86-64)**: extract the `.tar.gz` and run `MarioPartyTrinityRecompiled` in that folder. It needs glibc 2.35 or
  newer (Ubuntu 22.04, Debian 12 or later), a Vulkan driver, and GTK 3 and FreeType, which desktop distributions have;
  it brings its own SDL2.

## The ROMs

All three games are needed, each the USA release as a 32 MiB ROM. Other regions are not supported.

| Game | SHA-1 of the `.z64` |
|---|---|
| Mario Party | `1159bd56730094bfc71be30113e1cfc8bacf34f3` |
| Mario Party 2 | `166eda1c05670d337e2c3f15a5db528ae1e5d6e3` |
| Mario Party 3 | `6beb80ff822b96bcf85dcdb512e8b2b7969d8259` |

The launcher is a village whose places are its menu. At the first start, go to the lookout tower, Install Game / Mods,
which has a card for each game. Select ROM on any of them, or files dropped on the window, takes the three in any order,
one or several at a time (a byteswapped `.v64` or `.n64` too), and the line under the cards says what is still needed or
what is wrong with a file it refuses. The well in the middle, Start Game, lights up once all three are in, and a later
start asks for nothing. To go straight to the game from then on, set Launcher to Skip (Game Options, Quick Options); Exit
to Launcher, where you quit a game, brings the village back. The version you run is in the bottom left corner, and beside it how many of the ROMs are in.

The bulletin board, What's New (Y from anywhere in the village), has the notes of every recent release. When there is a
newer one the board says so, and Update and Restart on its page downloads it, puts it in the program's place and starts
it: your saves, settings and ROMs stay. The launcher looks at each start; Check for Updates in Game Options turns that
off.

Quiver Launcher and RecompLauncher can find the three among your files and hand them to the
program, which then starts with all three in: each release has the `recomplauncher.json` they read, made from the three
games' own by `cmake/inject.cmake`.

The ROMs, settings and saves are kept in the program's own folder, `%LOCALAPPDATA%\MarioPartyTrinityRecompiled` on
Windows and `~/.config/MarioPartyTrinityRecompiled` on Linux, or beside the program with a `portable.txt` there. It
shares nothing with an install of the single games. A launcher that sets `RECOMPLAUNCHER_DATA` to a folder, as
RecompLauncher and Quiver Launcher do, has everything the program writes kept there instead.

## What's in it

### Boards

Board select has a page for each game, flipped with L (or Z, a controller's left trigger) and R: MP3's own six, MP2's six and MP1's eight.
Every one is open from the start, MP1's and MP2's each with its own picture, name, difficulty and story.

A guest board has its own game's map, spaces, look, music and events, and computer players decide at those events as
they do there. Chance Time, the Bowser spaces, the party's opening and its Superstar ending are that game's too. MP3's
items work on every board, but for the few a board has no use for (no Koopa Kard where there is no bank).

| Mario Party | Its own events |
|---|---|
| DK's Jungle Adventure | Whomps in the way, coin gates and the boulder |
| Peach's Birthday Cake | Piranha Plants that steal Stars, and the Flower Lottery |
| Yoshi's Tropical Island | Thwomps' tolls, and Toad and Bowser trading islands |
| Wario's Battle Canyon | Cannons between the plateaus, and the Fly Guy's rides |
| Luigi's Engine Room | Red and blue doors, the pipe and the steam |
| Mario's Rainbow Castle | Toad and Bowser taking turns at the top |
| Bowser's Magma Mountain | The eruption, and roulettes for the shortcuts |
| Eternal Star | Seven keepers to duel for their Stars, and the warps |

| Mario Party 2 | Its own events |
|---|---|
| Western Land | The train and the Hootenanny |
| Pirate Land | Thwomps' tolls, the pirates' cannons and Sushi's ride |
| Horror Land | Day and night, the Whomps, Mr. I and Big Boo |
| Space Land | The Bowser Coin Beam and the Snifit Patrol |
| Mystery Land | The warps, the Slow Curse and the UFO rides |
| Bowser Land | Bowser's Parade, his bank and his Item Shop |

The party setup also asks for MP1's extras: the Event Block and the Speed, Slow, Warp, Plus and Minus Blocks. They are
on for MP1's boards until you turn them off, and off for MP2's and MP3's until you turn them on. On an MP1
board it asks for the Item Shop too, off at first: MP3's item shops on the board, which MP1's boards never had. Battle
Spaces there, off at first too, makes three or four of its spaces MP2's and MP3's battle spaces. Game Guy Spaces, off at first, puts MP3's Game Guy on
MP1's and MP2's boards: one space on an MP1 board, two on an MP2 one. Same-Space Duels, off at first, starts a duel on
any turn when a player lands on another's space, on every board.

### Minigames

- All six of MP3's roulettes (4-player, 1 vs 3, 2 vs 2, Item, Battle and Duel) draw from MP3's and MP2's minigames of
  their kind, and all but Battle and Duel, which MP1 has none of, from MP1's. Each is listed by its own name with its
  game's logo beside it. Party setup's Mini-Game option can leave a game's minigames out, or pick them one by one.
- What a minigame pays goes back to the board: its coins, the Battle's pot, an item or the Duel's stakes.
- The minigames MP2 remade from MP1 (Bumper Balls, Face Lift, Bobsled Run...) are in twice, each game's own version.
- MP1's 1-player minigames (Memory Match, Ground Pound, Bumper Ball Maze...) are in the Item roulette, played alone for
  coins in place of an item.
- MP3's Mini-Game Room holds the guests' minigames too, on pages of their own, MP1's 1-player ones on the Item shelf
  and the secret ones (Bumper Ball Maze, Driver's Ed) on the ??? shelf.
  One opens there once it has come up in a party, and its best times and distances are kept. MP2's Driver's Ed, which no
  party has, is there from the start, its five courses each with their best time.
- A coin bank keeps every party's coins, a Star as 50, and buys minigames not played yet in the Mini-Game Room. Bank
  on the green computer in MP3's Peach's Castle shows what is in it, and sells Mario Party 2's five costumes there, to wear on
  any board (L and R on the character select change one character's, Z changes their colour), five outfits in a
  board's colours for the whole party (Start on the character select), each once you have played that board, colours for
  every character, ten for Yoshi and five for each of the others, and four special banks that can make a party's coins
  more, Mario Party 1's Lucky Box and Casino Box among them.
- The computers in MP3's Peach's Castle have pages for all three games: the minigame records, and each board's games
  played and wins by character.
- The Sound Room there plays the songs and sounds of all three games: MP2's play lists, MP1's Juke Box and its parrot.

### Characters and items

- All eight of MP3's characters play everything. Daisy and Waluigi, whom MP1 and MP2 never had, play those games'
  minigames as themselves, with their own models, faces, names and voices.
- Toad, Baby Bowser and Belltop can play too, made from your own Mario Party 3. Press Start on a party's character
  select to open the bar at the top, and Z there turns New Characters on: a third row, with them in it. They are off at
  first, and your choice is kept.
  Each is marked Experimental there until it is well tested.
  They look and sound like themselves in all three games. A few things made for one character in MP1's and MP2's
  minigames (a car, a doll, a bowling pin) are still those of the character whose place each takes. Not in online play.
- Daisy and Waluigi can be played in MP3's Story Mode too, where Luigi, Peach and Wario take the parts they leave open.
- MP2's Bowser Bomb is an item here, on every board, won in MP2's Item minigames. At the end of the round, Bowser comes
  out, rolls three dice and takes every coin of each player he passes. Turn it off on the Party Options page of the party's setup to play without.
- Party Options, after Bonus in a party's setup, is one page for what shapes the party: extra dice blocks, the item
  shops and battle spaces a board of Mario Party 1 can have, Game Guy spaces on Mario Party 1's and 2's boards, duels on
  any turn, the Bowser Bomb, and the five new items below.
- Five new items can turn up at Toad's Item spaces and in his shop, made by nreezs: a Dash Mushroom for 5 more spaces, a
  Gold Flower for coins, a Warp Pipe to another player's space, a Super Warp Block to trade places with a player you
  pick, and a Custom Dice Block to pick your roll. They are off at first, each with its own row in Party Options, and
  marked Experimental there until they are well tested.

### On a PC

- Widescreen, high resolutions and high frame rates, in all three games' parts.
- One set of settings for the three, in the menu (Esc), Character Models and 2D Backgrounds among them.
- A gamepad for each player, up to four, or the keyboard for player 1. To choose who plays which, press Assign Players
  on the menu's Controls tab. The same tab has each player's own buttons, rumble strength and stick deadzone.
- Fast-Forward: hold the right bumper, or Tab, to play the game three times as fast, for the computer players' turns or
  an event seen before. The music and sounds keep their normal speed. Game Options sets its speed (2x to 5x),
  whether it is held or pressed on and off, and how loud the game is meanwhile, down to silent.
- Options that skip a wait, under Quick Options in Game Options and off at first. Launcher starts the game
  without the village, Startup Logos goes straight to the title screen, Title Screen to the choice of a save file, Mode
  Rules starts Battle Royal, Duel and the Mini-Game Room without asking whether you want to hear the rules, and Board
  Introduction starts a board at the first star's place and the first turn, the players in a random order. Quick Bank,
  Quick Shop and Quick Boo shorten those stops on a board (the bank and Boo on Mario Party 2's and 3's boards), and
  Quick Game Guy and Quick Doors cut what Game Guy and a locked door say.
- Rewind and save states, once Rewind and Save States is on (in Game Options; off by default, from the next start): hold the
  left stick pressed in, or Backspace, to go back through the last minutes. F5 keeps one moment and F7 returns to it,
  until the program closes. The Controls tab binds them to a gamepad. Not in online play.
- Mods made for Trinity, and RT64 texture packs, from the launcher's Mods. Mods for the three games' own Recompiled
  programs don't load here, but can be ported: `docs/mods.md`.

### Online play (experimental)

Two to four people play a whole party together over the internet, each on their own computer. It is new and has been
played by few people so far: when something goes wrong in it, please open an
[issue](https://github.com/n64hub/mario-party-trinity-recomp/issues).

- Choose **Online Play** at the observatory, or, in the game, in Party Mode, at the red grid in the ground. One player
  hosts with a room code and sends it to the others, who join with it. The match starts from the room when everyone is ready.
  Most home routers need no setup. Two strict ones may not reach each other: the game then says so, and the host can forward
  a port on theirs and be joined by address.
- Everyone needs the same version of the game and the same mods; the room says what differs. Windows and Linux players
  can play together. Settings may differ. The few that change the game itself, such as Board Movement and Character
  Models, are the host's for everyone while the match lasts, and your own again after it. Window, graphics, frame rate
  and sound are each player's own.
- A press takes effect once it has reached everyone, so the delay grows with the distance between you. The game keeps
  it as short as the connection allows. A wired connection helps.
- Everyone plays on a copy of the host's save. No one's own save changes.
- The players' computers connect straight to each other, so the others in your room can see your internet address: your
  home's (IPv4) and, where your provider has it, your computer's own (IPv6). Play with people you trust, and give the
  code only to them.

## Not there yet

- The guests' minigames in MP3's other minigame modes, beyond the Mini-Game Room.

What players have found is in the [issues](https://github.com/n64hub/mario-party-trinity-recomp/issues). When something
looks wrong, open one with the release's version, the board or minigame and a picture or clip.

## Docs

- `docs/vision.md`: what the game should be, and how to choose where nothing is decided yet.
- `docs/decisions.md`: the design decisions, one a line, with what is not built yet and the open questions. A
  change that makes a design call adds it there.
- `docs/boards.md`: how another game's board is rebuilt in MP3, and how to test one.
- `docs/menus.md`: MP3's menus and how they hold every board and minigame.
- `docs/characters.md`: Daisy and Waluigi in the guest games and in Story Mode.
- `docs/mods.md`: installing mods, making them for Trinity, and porting an MP3 mod.

## Building

Clone with the games' recomps:

    git clone --recursive https://github.com/n64hub/mario-party-trinity-recomp

The build reads the three ROMs, which never go into git. Put them in `roms/` as `marioparty.us.z64`,
`marioparty2.us.z64` and `marioparty3.us.z64`, or under the same names in each game's own `roms/`
(`lib/mario-party-recomp/roms/`, `lib/mario-party-2-recomp/roms/` and `lib/mario-party-3-recomp/roms/`).

### Linux

    tools/build.sh

Run it in MP3's Linux build image (`lib/mario-party-3-recomp/tools/docker/Dockerfile.linux`), from the
repository's root. The program and what it reads beside it are staged in `build/stage`.
With `CCACHE_DIR` set to a folder that outlives the container, a later build in
another checkout compiles only what changed; the shaders are kept beside it, in `$CCACHE_DIR-dxc`.

### Windows

    tools/build_windows.sh [<jobs>]

Cross-built on Linux with clang-cl and lld-link, in the image `tools/docker/Dockerfile.windows` makes, from the
repository's root:

    docker build -t trinity-windows - < tools/docker/Dockerfile.windows
    docker run --rm -v "$PWD:/src" -v trinity-ccache:/ccache -w /src trinity-windows tools/build_windows.sh

Building the image downloads Microsoft's C runtime and Windows SDK from Microsoft and accepts their license. The
program and its DLLs are staged in `build/windows`.

### Testing

`COMBINED_MP2_ROM` and `COMBINED_MP1_ROM`, set to a ROM's path, are read over the stored MP2 and MP1 ones (and
`marioparty2.us.z64` or `marioparty.us.z64` in the directory it is run from when none is stored). A file that is not
that game is passed over for the next. `COMBINED_MP2=0` plays
MP3's minigames alone, `COMBINED_MP2=2` MP2's alone, `COMBINED_MP1=0` leaves MP1 out, and `COMBINED_MP1=2` with
`COMBINED_MP2=0` plays MP1's alone where it has them. `docs/boards.md` (Testing a board) has the boards' own.

### Releases

    tools/release.sh windows | linux | boot windows | publish [--prerelease]

Each release is a GitHub release with both builds, tagged `v<version>` (`COMBINED_VERSION` in
`cmake/inject.cmake`, which the launcher shows) and its notes in `releases/`. The script's header says how.

## How it's built

- **The three games** are their own recomps, unchanged, each at its own pin in `lib/`. All three pin the same
  N64ModernRuntime, RT64 and RecompFrontend.
- **One runs at a time.** `runtime-patches/slots.patch` gives the runtime a slot for each game. The others are parked
  with their threads waiting, and a switch, a few milliseconds inside a fade to black, swaps the whole state: memory,
  scheduler, timers, overlays, ROM and save.
- **They meet in one file.** `src/combined.cpp` switches to MP1 or MP2 with MP3's players when a minigame or a scene of
  theirs comes up, and brings the outcome back. Its header lists what crosses.
- **The guests' boards are MP3 code.** `mp3-patches/boards.c` and `src/boards.cpp` play one on Chilly Waters' overlay
  with its setup replaced, reading the map, spaces, pictures and music from the guest's ROM as it runs
  (`docs/boards.md`).
- **The rest are patches to each game**, for this program only: `mp3-patches/` (the roulettes, board select, the
  Mini-Game Room, the title, the items), and `mp1-patches/` and `mp2-patches/` for the guests. Each file's header says
  what it does.
- **The games' names never meet.** On Linux each guest is linked into one object with its names made local
  (`tools/build.sh`). Windows has no such partial link, so each guest's names get a prefix, `mp1_` or `mp2_`
  (`tools/build_windows.sh`, `tools/coff_names.py`).

## Thanks

Thanks to [clintosfan](https://github.com/clintosfan), who has played it build after build, reported what was off in
its boards and minigames, and sent fixes for some of it, and to [Fridolin86](https://github.com/Fridolin86), who works
on it too.

Online play is built from [drwienerful](https://github.com/drwienerful)'s netplay for Mario Party 3.
[emmabyte](https://github.com/emmabyte) proposed online play for Mario Party, built its first version and wrote parts
of the engine it runs on.

## License

GPL-3.0 (`LICENSE`), as the three recomps it is built from.
