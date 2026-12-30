# Mods

Trinity loads mods made for Trinity: N64Recomp mods (`.nrm` files) whose `game_id` is `mariopartytrinity`. A mod made
for Mario Party: Recompiled, Mario Party 2: Recompiled or Mario Party 3: Recompiled doesn't load here. Installing one
shows a message that names it and copies nothing. One put in the `mods` folder by hand isn't in the list of mods, and only
the program's output says why ("Mod is for a different game"). Its maker can port it (below). Why is decision 64
(`docs/decisions.md`).

## Installing a mod

In the launcher, before Start Game, go to the lookout tower, Install Game / Mods, and press Install Mods, or drop the
`.nrm` onto the window. A `.zip` with mods in it goes the same two ways. Or put the `.nrm` in the `mods` folder yourself
(Open Mods Folder there opens it; a `.zip` in it isn't read) and press the round arrow, which looks in it again. The
folder is in the one Trinity keeps its settings and saves in:

| Windows                                            | Linux                                          |
|----------------------------------------------------|------------------------------------------------|
| `%LOCALAPPDATA%\MarioPartyTrinityRecompiled\mods`  | `~/.config/MarioPartyTrinityRecompiled/mods`   |

Started by RecompLauncher, it is the folder the Open Mods Folder button on the game's page opens.

Turn a mod on with its switch in the list there: the mods turned on load when the game starts. Details has what the mod
says of itself, its own options (Configure), and the list, to drag the mods into another order. RT64 texture packs
(`.rtz`) are installed the same way; one with a `mod.json` in it needs `mariopartytrinity` as its `game_id` too, one
without goes in as it is.

## What a mod can change

Trinity is MP3's program with the other two games as guests in it, and a mod is loaded into MP3's:

- It reaches everything MP3's code runs: the menus, the party, every board (MP1's and MP2's boards are rebuilt in
  MP3), MP3's items and MP3's minigames.
- It doesn't reach what runs in MP1 or MP2 themselves: their minigames, and the scenes they play for their own boards
  (Chance Time, the Bowser space, the party's end). The runtime's mod loader knows one game, the one that starts.

## Making a mod

As for MP3: the engine's [docs/mods.md](https://github.com/n64hub/mario-party-engine/blob/main/docs/mods.md) has the
template, the compiler's flags, `RecompModTool` and an example. For Trinity:

- In `mod.toml`, `game_id = "mariopartytrinity"`, and `minimum_recomp_version` is the Trinity release the mod needs.
- The symbols are MP3's, `syms/marioparty3.us.syms.toml` and `syms/marioparty3.us.datasyms.toml`, and `RecompModTool`
  is the N64Recomp MP3 pins, both from the
  [mario-party-3-recomp](https://github.com/n64hub/mario-party-3-recomp) this repo pins in `lib/mario-party-3-recomp`.
- `RECOMP_PATCH` can't replace a function that MP3's patches, its engine's or Trinity's own (`mp3-patches/*.c`) already
  replace: the mod then doesn't load. Prefer `RECOMP_HOOK` and `RECOMP_HOOK_RETURN` there. `RECOMP_FORCE_PATCH` replaces
  the function anyway, and what the patch did goes with it: the guests' boards, items and minigames hang on Trinity's.

## Porting an MP3 mod

1. Change its `game_id` to `mariopartytrinity` and its `minimum_recomp_version` to a Trinity version, and build it again.
2. Look for each function it replaces in `mp3-patches/`: one that is there has to be hooked instead, or carry what
   Trinity's patch does.
3. Play it on a board of each game. An MP3 mod knows MP3's boards, items and minigames; a party here also has MP1's and
   MP2's, with board numbers and minigame numbers MP3 never had.

An MP1 or MP2 mod can't be ported as it is, since its code is that game's. What it does to a board can be written anew
for the board's MP3 rebuild (`docs/boards.md`).
