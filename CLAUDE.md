# CLAUDE.md

Mario Party Trinity: Recompiled: Mario Party 3's party with Mario Party 1's and 2's boards and minigames, in one
program built from the three games' own recomps (README).

## Rules

- No ROM, nor anything made from one, in git, a PR or a release. The program reads MP2's and MP1's ROMs from its
  config folder through `src/roms.h` (`read_guest`, `stored_path`), never from beside the executable.
- There is no CI. A change's check is its own: one build, for Windows (`tools/release.sh windows`) or for Linux
  (`tools/build.sh`; README, Building), and, where the change shows in play, a frame dump of that build playing what it
  touched, looked at before it lands. A change no frame shows (a crash report's text, say) is checked by running what it
  changes instead. The other system's build is left to the release, which builds both.
- A change to what only one system's build runs, or runs its own way, is built for that system before it lands: for
  Windows `tools/build_windows.sh`, `tools/coff_names.py`, `tools/guest_settings.txt` and a `_WIN32` branch, for Linux
  `tools/build.sh` and the branch beside a `_WIN32` one, and for both `cmake/inject.cmake`. The other build never runs
  those parts, so a break in them otherwise first shows at the next release and holds it up for a fix PR (v0.1.37: a
  `NameError` in `coff_names.py`, merged after a Linux build only).
- `docs/vision.md` is where the game is going. Read it before starting any work here, not only when a question has no
  answer, and weigh the work against it: what to do first, how far to take it, how it should look and play. Work that goes
  against it, or that rests on a point under its To be settled, is raised before it is built, not decided in passing. The
  pull request says which way it went and why when the page left a choice.
- A design call goes in `docs/decisions.md` (its next free number, never renumbered). A decision there holds where it
  differs from the vision, until it is made over.
- The repository is public: write for a stranger, nothing about a contributor's machines, accounts or ROMs.

## Releasing

Every release is a GitHub release, not a prerelease, and the page (`docs/web.md`) is published from the same commit once
the release is out.

- A change the program runs (its code, a patch, a pin) adds what the player gets as a file of its own,
  `releases/next/<short name of the change>.md`, holding its line of the notes (`- **What changed.** ...`), so two
  changes never write to the same file. A change it doesn't run (docs, a tool) adds none and releases nothing.
- While other work on the game is under way, a change lands and cuts no release: one release carries them all, cut
  when that work is done. A change landing alone is released by its own work, its PR being the release.
- A release first moves `lib/mario-party-recomp`, `lib/mario-party-2-recomp` and `lib/mario-party-3-recomp` to each
  game's newest release (its latest `v<version>` tag), so the fixes the three games shipped since come with it, each
  with a file in `releases/next/` saying what the player gets from it. Whoever cuts the release does it, a batch's
  release as much as one change's.
- A release bumps `COMBINED_VERSION` in `cmake/inject.cmake` and moves the lines in `releases/next/` to
  `releases/v<version>.md` (`tools/release.sh notes`), which then takes the last release's shape around them. From
  that commit on main, with the three ROMs in place:
  `tools/release.sh windows` and `tools/release.sh linux` (each in its build image), a frame dump of the Linux build
  looked at, `tools/release.sh boot windows` (the zip booted as a player starts it, playing its play plan; the
  script's header), then `tools/release.sh publish`, which makes the release `v<version>` with both archives, and
  refuses a zip that hasn't booted. Its link goes in the hand-back.
- Publishing a release posts it to the Discord server's releases channel (`.github/workflows/discord-release.yml`): its
  title, a link and the bold start of each `- ` line of its notes, so that bold start says by itself what the player gets.
- The page has everything the release has: its publish builds it (`tools/build_web.sh`) and plays it with
  `tools/play_plan.json` in Chrome and in Firefox first. A change to an `EMSCRIPTEN` branch, `tools/build_web.sh` or
  `tools/wasm_names.py` is checked by a web build and a play of it before it lands, since the desktop builds never run
  them.
