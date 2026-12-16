# CLAUDE.md

Mario Party Trinity: Recompiled: Mario Party 3's party with Mario Party 1's and 2's boards and minigames, in one
program built from the three games' own recomps (README).

## Rules

- No ROM, nor anything made from one, in git, a PR or a release. The program reads MP2's and MP1's ROMs from its
  config folder through `src/roms.h` (`read_guest`, `stored_path`), never from beside the executable.
- There is no CI. A change's check is its own: the Linux build (`tools/build.sh`, README, Building) and, where the
  change shows in play, a frame dump of the program playing what it touched, looked at before it lands. A change no
  frame shows (a crash report's text, say) is checked by running what it changes instead.
- A change to what only the Windows build runs, or runs its own way (`tools/build_windows.sh`, `tools/coff_names.py`,
  `tools/guest_settings.txt`, `cmake/inject.cmake`, a `_WIN32` branch), is also built for Windows before it lands:
  `tools/release.sh windows` in its image (README, Building), which stops where the Windows build would. The Linux
  build never runs those parts, so a Windows-only break otherwise first shows at the next release and holds it up
  for a fix PR (v0.1.37: a `NameError` in `coff_names.py`, merged after a Linux build only).
- A design call goes in `docs/decisions.md` (its next free number, never renumbered).
- The repository will be public: write for a stranger, nothing about a contributor's machines, accounts or ROMs.

## Releasing

Every release is a GitHub prerelease, and there is no web page to publish. All prereleases stay until the repository
goes public, and then every one of them is deleted: none is deleted before.

- A change the program runs (its code, a patch, a pin) adds what the player gets to `releases/next.md`, a line under
  the others (the first change after a release makes the file). A change it doesn't run (docs, a tool) adds none and
  releases nothing.
- While other work on the game is under way, a change lands and cuts no release: one release carries them all, cut
  when that work is done. A change landing alone is released by its own work, its PR being the release.
- A release first moves `lib/mario-party-recomp`, `lib/mario-party-2-recomp` and `lib/mario-party-3-recomp` to each
  game's newest release (its latest `v<version>` tag), so the fixes the three games shipped since come with it, each
  one's line in `releases/next.md` saying what the player gets from it. Whoever cuts the release does it, a batch's
  release as much as one change's.
- A release bumps `COMBINED_VERSION` in `cmake/inject.cmake` and moves `releases/next.md` to `releases/v<version>.md`:
  what the player gets, in the last release's shape. From that commit on main, with the three ROMs in place:
  `tools/release.sh windows` and `tools/release.sh linux` (each in its build image), a frame dump of the Linux build
  looked at, `tools/release.sh boot windows` (the zip booted as a player starts it, playing its play plan; the
  script's header), then `tools/release.sh publish`, which makes the prerelease `v<version>` with both archives, and
  refuses a zip that hasn't booted. Its link goes in the hand-back.
