# Mario Party combined recomp

One desktop program holding three recompiled games, Mario Party 3 (the host), Mario Party 2 and Mario Party 1 (the
guests), all alive at once: an MP3 party's minigame roulette draws from MP3's and MP2's minigames of each kind
(free-for-all, 1 vs 3, 2 vs 2), an MP2 one it lands on is played in MP2, and its coins go back to the MP3 board. MP1
plays its own minigames the same way; the roulette does not draw them yet (`COMBINED_MP1_MINIGAME` plays one for a
test).

- `lib/mario-party-3-recomp`, `lib/mario-party-2-recomp`, `lib/mario-party-recomp`: the three recomps, as they are, at
  their own pins. All three pin the same N64ModernRuntime, RT64 and RecompFrontend.
- `runtime-patches/slots.patch`: the runtime change, over MP3's N64ModernRuntime: three game slots, one running, the
  others parked with their game threads waiting, and a switch between them (`recomp::slots::switch_to`). What it switches
  is listed in the patch's own comments: the game's RDRAM, its scheduler queue, external and blocked messages, timers,
  VI/SP/DP/AI/SI events, audio rate, overlay and function tables, ROM, save, current game and RSP microcode.
- `src/combined.cpp`: how the games meet (its header). MP2 boots once at MP3's first frame, MP1 at the next, and each
  waits at its first overlay trip, before it shows anything. An MP3 board going to the instructions of an MP2 minigame
  its roulette landed on switches to MP2, which goes to that minigame's explanation with MP3's players; the minigame's
  coins come back into MP3's players, and MP3 goes on to its own minigame results. MP1 goes to its own minigame's
  explanation the same way. Each game's omOvlGotoEx hook (its `mp_survey_goto`) reaches it first.
- `mp3-patches/roulette.c`: MP3's minigame roulette, its pool of each kind MP3's minigames and all of MP2's, each shown
  by its own name; MP2's go into MP3's history of recent minigames, so MP3's rule against repeats covers them too.
  `tools/build.sh` adds it to MP3's patches for the combined program only (the plain MP3 build goes first, without it).
- `tools/build.sh`: the Linux build (in MP3's `tools/docker/Dockerfile.linux` image); `tools/apply_runtime_patches.sh`
  patches the runtimes first.

No ROM or anything made from one is kept here: put `marioparty.us.z64`, `marioparty2.us.z64` and `marioparty3.us.z64`
into each game's `roms/` to build, and `marioparty2.us.z64` and `marioparty.us.z64` beside the program (or
`COMBINED_MP2_ROM`, `COMBINED_MP1_ROM`) to run it.
