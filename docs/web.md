# The web page

Trinity plays in a browser too: `MarioPartyTrinityRecompiled.html`, all three games in one page as they are in one
program, with the village as its launcher. It is built with Emscripten on N64Recomp-browser's `frontend/` and drawn
through WebGPU, as Mario Party 3's own page is (`lib/mario-party-3-recomp/docs/web.md`), since Trinity is Mario Party
3's program with its two guests linked in. The page holds no ROM and nothing made from one: a player gives it their own
three.

What is Trinity's own is here: `tools/build_web.sh`, the `EMSCRIPTEN` branches of `cmake/inject.cmake` and `src/`, and
the play plan (`tools/play_plan.json`). The rest is N64Recomp-browser's, at the commit
`lib/mario-party-3-recomp` pins: Trinity has no pin of its own, so its page moves with Mario Party 3's.

## Build it

On Linux with Docker, with the three ROMs where the desktop builds read them (README, Building):

```bash
tools/build_web.sh                  # [jobs] [cmake arguments]
```

It builds `build/web/MarioPartyTrinityRecompiled.html` with its `.js`, `.wasm` and `.data`, in the image Mario Party 3's
page is built in. The guests are compiled by their own `CMakeLists.txt` and every name they define gets its game's prefix
(`mp2_`, `mp1_`), as in the Windows build. `llvm-objcopy` renames nothing in a WebAssembly object, so
`tools/wasm_names.py` writes the renamed objects itself. The script's header says each step.

Serve `build/web` over HTTP from localhost and open the page in Chrome or Firefox with WebGPU. Install Game takes the
three ROMs, several in one pick or one at a time.

## What the page leaves out

A page can't start itself again, write beside itself or load code, so some of what the desktop program has isn't there:
Exit, mods and added characters (the lookout tower is Install Game alone), Update and Restart, and Rewind and the save
states. Everything else is the same game: every board, every minigame, the coin bank, the records and the options.

Online play is in the page but hidden, as on Mario Party 3's: it shows when the address asks for it with
`?MPNET_ONLINE=1` and names a mailbox a page can reach (Mario Party 3's `docs/web.md`, Online play).

Saves, records and settings are kept in the browser, in IndexedDB, with the ROMs. Clearing the site's data clears them.

## The shader list

A shader the page wasn't built with is compiled as the game first draws with it, so the page is built with a list.
`cmake/web_shaders.cmake` puts four in one: `src/web_shaders.txt`, with what only Trinity draws, then the three games'
`src/rt64_shaders.txt`, each guest's with its sections named after its game (`mp2_`, `mp1_`). Trinity's and Mario Party 3's
first part are built before the first frame. The rest is built a section at a time, as the game first draws from it.

The games' pages start with Texture Filtering at Nearest and See-Through Models at Smooth, and Trinity's starts with both
at Original, as the desktop program does. So the list has every section twice:

- Nearest draws a game's shaders with their text filter cleared (bits 12 and 13 of a line's second word), so the games'
  lists have them that way. Original draws them with the filter the game set. That is nearly always bilinear, and
  `src/web_filters.txt` has the ones where it is not. The sections with the filters back come first.
- The games' sections as they are follow, named `nearest_`, for a player who picks Nearest. Only the half the player's
  setting uses is built ahead (`runtime-patches/prebuild.patch`); one who changes it while the page runs gets the other
  half's shaders as the game wants them.

Smooth and Original see-through models are both in Mario Party 2's sections.

A shader a play still misses is in its log as `shader missed: <the line>`, and goes in `src/web_shaders.txt` as the log has
it: its Nearest line is made from it. If a game's list has it under another filter, add its filter to
`src/web_filters.txt` instead.

To record: play a game's `tools/shader_plan.json` with N64Recomp-browser's `tools/record_shaders.mjs` on that game's own
page, with `"texture_filter": "Original"` (and Mario Party 2's `"see_through_models": "Original"`) in the page's
`graphics.json` before its first boot.

## The plan

`tools/play_plan.json` plays the page as a player does, for N64Recomp-browser's `tools/play_page.mjs`: the three ROMs in
one pick (the ROM given is a folder with the three in it), Start Game, Mario Party 1's title, Mario Party 3's file select, a Battle
Royale party on a board of Mario Party 1's, whose opening is Mario Party 1's own, a turn on it, and the minigame the
roulette lands on, which can be any game's. Its header says each step and which word of memory each waits on.

`tools/shader_plan.json` is the same way in as far as a party's setup, without pictures: the short play that checks a
published page boots.
