# Mario Party combined recomp

One desktop program holding two recompiled games, Mario Party 3 (the host) and Mario Party 2 (a guest), both alive at
once: an MP3 party's minigame roulette draws from MP3's and MP2's minigames of each kind (free-for-all, 1 vs 3, 2 vs
2, Item, Battle and Duel), an MP2 one it lands on is played in MP2, and what it pays (coins, the Battle's pot, an
item, the Duel's stakes) goes back to the MP3 board.

- `lib/mario-party-3-recomp`, `lib/mario-party-2-recomp`: the two recomps, as they are, at their own pins. Both pin the
  same N64ModernRuntime, RT64 and RecompFrontend.
- `runtime-patches/slots.patch`: the runtime change, over MP3's N64ModernRuntime: two game slots, one running, the
  other parked with its game threads waiting, and a switch between them (`recomp::slots::switch_to`). What it switches
  is listed in the patch's own comments: the game's RDRAM, its scheduler queue, external and blocked messages, timers,
  VI/SP/DP/AI/SI events, audio rate, overlay and function tables, ROM, save, current game and RSP microcode.
- `src/combined.cpp`: how the two games meet (its header). MP2 boots once at MP3's first frame and waits at its first
  overlay trip, before it shows anything. An MP3 board going to the instructions of an MP2 minigame its roulette landed
  on switches to MP2, which goes to that minigame's explanation with MP3's players; the minigame's coins come back into
  MP3's players, and MP3 goes on to its own minigame results. Both games' omOvlGotoEx hooks (each game's
  `mp_survey_goto`) reach it first.
- `mp3-patches/roulette.c`: MP3's minigame roulette, its pool of each kind MP3's minigames and all of MP2's, each shown
  by its own name; MP2's go into MP3's history of recent minigames, so MP3's rule against repeats covers them too.
  `tools/build.sh` adds it to MP3's patches for the combined program only (the plain MP3 build goes first, without it).
- `mp3-patches/bowser_bomb.c`: MP2's Bowser Bomb as MP3's item 20, an Item minigame's prize: held in a slot with its
  icon, not used from the item menu (which says why), and at the round's end, on a board with Baby Bowser, Bowser comes
  from his space, rolls three dice and takes every coin of each player on a space he steps on. Not on MP1's or MP3's
  boards yet, which have no Baby Bowser.
- `tools/build.sh`: the Linux build (in MP3's `tools/docker/Dockerfile.linux` image); `tools/apply_runtime_patches.sh`
  patches the runtimes first. MP2's names that MP3 has too are kept apart by one partial link and local names.
- `tools/build_windows.sh`: the Windows build, cross-built with clang-cl and lld-link (in the image both games' own
  Windows builds are made in), staged in `build/windows`. COFF has no partial link, so `tools/coff_names.py` renames
  every name MP2 defines `mp2_<name>` in all of MP2's objects instead, and they go on MP3's link line in MP2's own
  order (its patches first, so a patched function's copy is the one kept).

No ROM or anything made from one is kept here: put `marioparty2.us.z64` and `marioparty3.us.z64` into each game's
`roms/` to build, and `marioparty2.us.z64` beside the program (or `COMBINED_MP2_ROM`) to run it.
