# Mario Party combined recomp

One desktop program holding two recompiled games, Mario Party 3 (the host) and Mario Party 2 (a guest), both alive at
once: an MP3 party's 4-player minigame is played in MP2, and its coins go back to the MP3 board.

- `lib/mario-party-3-recomp`, `lib/mario-party-2-recomp`: the two recomps, as they are, at their own pins. Both pin the
  same N64ModernRuntime, RT64 and RecompFrontend.
- `runtime-patches/slots.patch`: the runtime change, over MP3's N64ModernRuntime: two game slots, one running, the
  other parked with its game threads waiting, and a switch between them (`recomp::slots::switch_to`). What it switches
  is listed in the patch's own comments: the game's RDRAM, its scheduler queue, external and blocked messages, timers,
  VI/SP/DP/AI/SI events, audio rate, overlay and function tables, ROM, save, current game and RSP microcode.
- `src/combined.cpp`: how the two games meet (its header). MP2 boots once at MP3's first frame and waits at its first
  overlay trip, before it shows anything. An MP3 board going to a 4-player minigame's instructions switches to MP2,
  which goes to its minigame's explanation with MP3's players; the minigame's coins come back into MP3's players, and
  MP3 goes on to its own minigame results. Both games' omOvlGotoEx hooks (each game's `mp_survey_goto`) reach it first.
- `tools/build.sh`: the Linux build (in MP3's `tools/docker/Dockerfile.linux` image); `tools/apply_runtime_patches.sh`
  patches the runtimes first.

No ROM or anything made from one is kept here: put `marioparty2.us.z64` and `marioparty3.us.z64` into each game's
`roms/` to build, and `marioparty2.us.z64` beside the program (or `COMBINED_MP2_ROM`) to run it.
