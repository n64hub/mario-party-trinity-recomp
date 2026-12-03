# Mario Party combined recomp (spike)

One desktop program holding two recompiled games, Mario Party 3 (the host) and Mario Party 2 (a guest), and switching
between them while both stay alive: the first experiment toward one combined Mario Party.

- `lib/mario-party-3-recomp`, `lib/mario-party-2-recomp`: the two recomps, as they are, at their own pins. Both pin the
  same N64ModernRuntime, RT64 and RecompFrontend.
- `runtime-patches/slots.patch`: the runtime change, over MP3's N64ModernRuntime: two game slots, one running, the
  other parked with its game threads waiting, and a switch between them (`recomp::slots::switch_to`). What it switches
  is listed in the patch's own comments: the game's RDRAM, its scheduler queue, external and blocked messages, timers,
  VI/SP/DP/AI/SI events, audio rate, overlay and function tables, ROM, save, current game and RSP microcode.
- `src/combined.cpp`: MP2 registered as slot 1, and a frame hook that switches by frame counts (its header).
- `tools/build.sh`: the Linux build (in MP3's `tools/docker/Dockerfile.linux` image); `tools/apply_runtime_patches.sh`
  patches the runtimes first.

No ROM or anything made from one is kept here: put `marioparty2.us.z64` and `marioparty3.us.z64` into each game's
`roms/` to build.
