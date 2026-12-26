# Design decisions

What Mario Party Trinity: Recompiled is meant to be, one decision a line. ⚠ marks a decision that is not built yet,
or only in part.

**Keep it current.** A change that makes a design call (what a player sees or does, what is in or out) adds it
here in the same change, and one that overturns a decision edits its line rather than adding a second. Numbers are
never reused or renumbered, so a comment can point at one: a new decision takes the next free number, under its
group.

## The program

1. One program plays every board and minigame of MP1, MP2 and MP3. MP3 is the host: its party, characters and rules.
2. It is called Mario Party Trinity: Recompiled, with its own exe, settings and saves (the name is set once, in `cmake/inject.cmake`).
3. It is a fourth repository that pulls in the three games' recomps at fixed versions, so their fixes carry over and the single games keep shipping.
4. It must feel like one game: the switch to another game is hidden in a fade, with the same window, controls and filtering.
5. MP1's and MP2's minigames are never rewritten: each plays in its own game's code inside the program. Each guest boots a stripped-down copy of its game and waits, parked, until it is needed.
6. The games exchange values only when one hands over to the other (`src/combined.cpp`). Going in: players, teams and coins. Coming back: places, coins, items and Stars.
7. All three ROMs are required. The launcher shows a row for each, takes them in any order, refuses a wrong file with a message, and keeps them in the program's own folder. Nothing from a ROM goes in git or a download.
8. Out of scope: playing MP1 or MP2 on its own, rewriting guest minigames in MP3's engine, and custom PartyPlanner64/Legacy boards (not yet).
9. Windows test builds go out as prereleases on the repository (no ROM in them), deleted once the work they test is on main. A version is an ordinary release.
56. The settings are MP3's, on its own tabs. A guest's setting MP3 has none of is added to them as the program's own and drives the guest's code through the guest's own switch: MP2's See-Through Models, on the Graphics tab, Smooth by default as in MP2. A setting the games share (2D Backgrounds, say) stays one, MP3's.

## Minigames

10. Every MP1 and MP2 minigame is in MP3's roulette of its kind (4-player, 1 vs 3, 2 vs 2, Battle, Item, Duel), under its own name, and plays in its own game. Battle and Duel are their own sets (MP2's and MP3's; MP1 has none) and draw nothing from the 4-player or 2 vs 2 pools.
11. The 18 minigames MP2 remade from MP1 are in twice, MP1's version and MP2's, each in its own game's kind.
12. Each roulette entry shows its game's logo, which is also what tells the two versions apart.
13. Picking is MP3's own, with no weighting by game, so MP3's own minigames come up about a third of the time. MP3's rule against recent repeats counts each version on its own.
14. 4-player, 1 vs 3 and 2 vs 2 minigames pay what their own game pays, losers' losses included.
15. Battle: the guest game's placings split MP3's pot on MP3's own results screen.
16. Duel: the guest game plays with no wager, and MP3's board handles the stake.
17. MP2's Item minigames pay an item. Nine of MP2's ten items exist in MP3; the Bowser Bomb came over as a new MP3 item.
18. MP1's 13 1-player minigames are in MP3's Item roulette: the player plays alone for MP1's coins, won or lost, and gets no item. Which kind an MP1 minigame is follows the lists MP1's own boards draw from (Ground Pound 1-player, Pipe Maze and Coin Shower Flower 1 vs 3); Bumper Ball Maze 1-3, in none of them, are 1-player ones.
19. MP2's explanation and results screens keep MP2's look for now, to be looked at later.
20. MP1's unused Bombsketball stays out.
51. Every minigame, MP3's own and the guests', ends in a fade to black and fades into what follows (its results), not MP3's stripes: one look after every minigame, and no Tumble from the board's wipe after a guest's. An MP3 minigame's other wipes out are fades too.
53. A computer player's Item roulette leaves out MP1's Bumper Ball Maze 1-3, which MP1 wrote no computer play for (the only MP1 minigame without it): a computer there stood at the start until time ran out.

## Boards

21. Every MP1 and MP2 board is rebuilt in MP3: map, spaces, look and music are read from the guest's ROM, and the board's events are rewritten as MP3 code (`docs/boards.md`).
22. A guest board plays as it does in its own game, with its original events and spaces and very few differences. That includes how a duel starts: on MP2's boards, also when two players share a space in the last five turns.
23. Items work on every board, MP1's too.
24. Spaces keep their own game's look and size (its own pictures; an MP1 space half an MP3 one), even where they work the MP3 way.
25. MP1's boards get no shop or bank, only what each board had. MP1's village shop is out; its board extras are party-setup options instead (37).
26. An MP1 Mushroom space rolls Mushroom or Poison Mushroom as in MP1, but gives it as MP3's item to keep rather than using it on the spot.
27. MP1's 1-player space and MP3's Item space each keep their own look but do the same thing: one roulette of MP1's 1-player games (which pay coins) and the item games, MP3's and MP2's (which pay items).
28. A board's Chance Time is its own game's, played in that game's code: MP1's on MP1's boards, MP2's on MP2's.
29. Bowser Bomb: it is held, and goes off at the end of the round. On an MP2 board, Bowser comes from Baby Bowser's space, rolls three dice and takes the coins of everyone he passes. It is only on MP2's boards (35).
30. Rejected for the Bomb: Bowser appearing at the old Star, at a random Star space or at the holder's space, and adding Baby Bowser to MP1's and MP3's boards.
31. A guest board runs inside one of MP3's own boards (Chilly Waters), with that board's map and spaces swapped for the guest's. At a fork, a computer player takes the shorter way to the Star.
32. A saved party remembers which guest board it is on, so resuming after a restart does not drop it onto Chilly Waters.
33. MP2's other five boards are rebuilt one at a time, after what every guest board needs (saving, portraits, MP2's sounds), with MP1's eight boards alongside.
34. A board's own characters are its own game's: on an MP1 board, MP1's Bowser, Boo and Chance Time at their own spaces and places; on an MP2 board, MP2's. Not MP3's. An MP1 board's Chance Time, Bowser space (his minigame included, whose losers pay him), Boo (MP3's Boo Bell rings him), Koopa at the start, Bowser's visits (DK's, Peach's detour, Yoshi's island place, Wario's cannon fare, Mario's castle top) and a board's own events that MP1 plays as a scene of their own (DK's Whomps, Peach's planting, robbing and Flower Lottery, Luigi's door switches, Mario's castle's swap, Yoshi's Thwomps and Bubba's swap, Wario's first cannon firing, cannon swap and Fly Guy) are MP1's own scenes, played in MP1, the board's MP3 version left for where MP1 can't play; MP1's windows have no portraits, so they show MP3's of the same character (a Whomp's, a Thwomp's, the Goomba's). An MP2 board's Toad, Koopa bank, Koopa shop and Boo are MP3's routines and rules (Chilly Waters') at MP2's places, with MP2's models (Toad, Boo), speaker portraits, lines and voices; Baby Bowser's Joint, MP3's shop a third of the time, stays MP3's. An MP2 board has MP2's Chance Time and Bowser space, played in MP2, Bowser's Multiplying Toads' fake Toad as in MP2, and Baby Bowser at his place and on the map.
35. Items a board can't use are left out of its prizes: Koopa Kard with no bank, Cellular Shopper with no shop, Skeleton Key with few gates, the Lamps where the Star doesn't move. The Bowser Bomb is only on MP2's boards.
36. Hidden blocks are each board's own game's. MP1's boards: MP1's Event Block, hidden on a blue or red space (Koopa gives 20 coins, Boo steals coins or a Star, Bowser takes 20 coins, all where fewer, none at none: MP1's code), each of the three MP1's own scene, played in MP1. MP2's boards: MP2's two (20 coins, a Star) when Bonus is on. The block itself looks like MP3's hidden block.
37. Party setup, beside the number of rounds and Bonus, has a board's own game's extras. On MP1's boards: the Event Block, the Speed and Slow blocks, and the Warp, Plus and Minus blocks, all on by default. MP1's No Koopa and No Boo are left out, so Koopa and Boo are always there, as in MP2 and MP3, which have no way to remove them (2026-12-11). MP1 sold these at its village shop; MP3 has no shop outside a party, so here they are options. As in MP1's code, each block the party has comes at random, 1 roll in 32, rather than being a die a player picks. They are rows on the setup after Bonus, on an MP1 board only (`docs/menus.md`).
38. Every board is open from the start: none of MP1's or MP2's unlocks (100 Stars, 980 coins, play every other board first).
52. On an MP1 board, the board's song plays on under MP1's own board scenes (Boo, Koopa, the Event Block's), as in MP1: never stopped or started over, lowered as MP1's scene code lowers it and back to the board's level as the scene ends. A scene with its own song (Bowser's) plays that song, the board's held where it was to the scene's end, not only till the scene's song ends: MP1's board's song is gone once Bowser's has played, and the rest of his visit is silent but for its sounds. (`docs/boards.md`, Music).
54. A guest board's party ends with its own game's end, played in that game: its Bonus Stars (when the party's Bonus is on) and its Superstar, to the fade after "YOU ARE THE SUPERSTAR!" (MP1's, MP2's). Then MP3's Results show the party's results, the guest's end song playing on under them in place of MP3's. The guest's first-clear story endings are left out. MP1 plays no Superstar when nobody has a Star, so there MP3's own end plays. MP3's Results rank by Stars and then coins; where the guest broke a tie its own way, the Results' order is MP3's. (`docs/boards.md`, The party's end).
55. On an MP1 board a player walks at MP1's pace, 19 a frame, so each step's length sets its time: a long step (DK's Jungle Adventure's bridges) takes longer, and an ordinary step about 8 frames, where MP3 takes every step in 10 whatever its length. MP2's and MP3's boards keep MP3's. MP3's walk speed option scales it as it scales MP3's own steps. A jump keeps MP3's frames (a jump to a marked space is MP1's, 58), but a jump past players longer than MP1's walk there would take is walked in MP1's time: MP1 never jumps past players, and the plank went by in a jump (#226).
57. A Reverse Mushroom on a guest board walks back along the board's real spaces, the way a forward walk comes, as MP3's does on its own boards: where two ways come into a space the player picks one, as at a fork; at a start (nothing comes into it) the walk turns onto the way forward, as at Chilly Waters' start; and a gate's or Thwomp's way isn't walked back into from its end, which would pass the toll or key without paying, though a player on it may walk back out (`docs/boards.md`, A reversed walk).
58. On an MP1 board a step that is a jump to a space its board marks as one (bit 0x8000, as off and onto Luigi's Engine Room's pipes) is MP1's jump, as high as MP1 makes it (180, in 20 frames at the walk speed option's middle), where MP3's, made for its 0.1 boards, was a tenth of it and the player slid through what it jumps over. A jump MP3 makes past players in the way stays MP3's, as high for the board's players. The option scales the jump's frames as MP3 scales its own.
59. On DK's Jungle Adventure every player the boulder chases runs, jumps and stands as the one whose turn it is does, each crying out in MP1's own recording of their voice. MP1 animated only the player whose turn it was and drew the others as small stiff figures; MP3's full models sliding along standing looked like a fault, and running looks better than either.
60. In the scenes MP1 plays for its own boards (34), the status boxes are MP3's, held items and all, as on the board around them, where MP1's own dark boxes stood in for them (#330). MP3's items hold there too: a Boo Repellant drives MP1's Boo off as it does MP3's, used without being asked, the 50 coins for a Star staying paid.
61. In the scenes MP2 plays for its own boards (34: Chance Time, the Bowser space, Last 5 Turns) the status boxes are MP3's too, held items and all, as in MP1's (60).
62. Outlined words in MP3's text windows keep MP3's letters, holes filled, on every board; v0.1.74 and v0.1.75 kept the holes open on guest boards, which read as hollow (#353). In a dialogue window an outlined word in the text's own blue (Toad, Baby Bowser) is a brighter blue, (57, 123, 255), as the plain (0, 0, 255) is as dark as the grey outline. The rest of the text keeps its blue.
63. No "unlock all", online either: the Mini-Game Room's minigames open by coming up in a party, as in MP3. One that comes up in an online party opens for every player in it, in their own room at home (41, 46); the match's save is still a copy that nobody keeps. (`docs/menus.md`, Unlocks).
64. Mods are Trinity's own (`game_id` `mariopartytrinity`), loaded into MP3's code. Mods for MP1, MP2 and MP3 as they are don't load: an MP3 mod is made for MP3 without Trinity's patches on it, and the runtime's mod loader knows only the game that starts, so MP1's and MP2's would need a loader each. Their makers can port them (`docs/mods.md`). MP1's and MP2's own minigames and scenes can't be modded yet.
65. MP3's Mini-Game option set to its easier set holds for MP1's and MP2's minigames too: each game's share of each kind is about MP3's, the ones easiest to pick up on a first try (`mp3-patches/roulette.c`'s `easy`). Before, only MP3's were cut.

## Menus

39. The menus grow out of MP3's own rather than separate screens, so it reads as one game (`docs/menus.md`).
40. Board select: a page per game, each board with its own picture, name, difficulty and story, each page titled with its game's logo. Boards not rebuilt yet are dimmed. Party mode only; Duel keeps MP3's boards. L and R flip the pages, shown as a strip of the games' logo tabs (45).
41. Mini-Game Room: each of Toad's shelves also holds MP2's and MP1's minigames of its kind, on pages titled with each game's logo, flipped with L and R as in 40. A guest minigame opens there once it has come up in a party.
42. Guest minigames keep their own records in the room.
43. The room pays nothing out, and Skip Rules skips a guest's explanation too.
66. A guest's book in the room shows what MP3's own do, a picture and the rules, the rules in the guest game's own words. Neither guest's ROM has a picture of its minigames and none is shipped, so each is taken on the player's PC as they play the minigame; until then its book has the words alone. In an online match no guest book shows one (`docs/menus.md`).

## Characters

44. Daisy and Waluigi play guest minigames in the place of a character nobody is playing (never DK), with MP3's model, Peach's or Luigi's motions, and their own face, voice and name (`docs/characters.md`). Built in both guests: a dir each with MP3's models (MP2's and MP1's), the names in each game's tables, and MP3's voice lines in each game's sounds. A minigame's own character files are theirs where MP3 has one to use or make one from (MP2's heads, Day at the Races' bubbles, Face Lift's gloves: `docs/characters.md`), made from MP2's own in their colours where MP3 has none in the minigame's style (MP2's Shell Shocked tanks and shells, Bowl Over's pins, Speed Hockey's cars), and the stand-in's otherwise. A head another model wears (Tug o' War's suit, Bowl Over's pins, the cars and tanks) is found by its name in tables of many shapes, so each guest has a dir per slot whose models name the head as that slot's character's, in place of a patch to each table. MP1's and MP2's per-player footsteps are MP3's own walk's and run's. In MP1 a guest's motion that Chance Time plays for the stand-in's length and waits for the end of (its three cheers) is retimed to the slot's character's own length where it is longer (Chance Time hung on Daisy's cheer); every other motion plays at its own pace (fitting them all looped Waluigi's idle after half a breath).

## Later

45. The game's own look, beyond MP3's, chosen from pictures: the title is one MARIO PARTY name with a red, green and blue 1 2 3 badge and a TRINITY ribbon (title B). In the menus, the pages' games are a strip of logo tabs in place of the "L logo R" window: the page's game's tab big and lit in the middle, the pages before and after small and dim either side, L and R badges at the ends; and each game's pages take their own colour, MP1's orange, MP2's green, MP3's blue as MP3 has it (menus D). MP2's explanation and results screens keep MP2's look for now (19).
46. Online play: every player switches to the same guest game on the same frame. One match for the whole party, MP3's netplay (its Online option in the launcher, after Start): the guests' own copies of the engine's netplay are left out of the program, so a guest's pad flush feeds MP3's match and its frames count on with MP3's. The match checker follows the game playing, with that game's own noise list (`src/online.cpp`). The settings two players must share are MP3's and 2D Backgrounds. The host's save carries the program's own files too, the guests' minigame records and the Mini-Game Room's played list, used for the match and not written over a guest's own. The three games' engines must lay out the netplay hooks alike (`tools/netplay_layout.sh` fails the build otherwise), so their pins move together. Just after a switch, a game is not handed the sound facts of frames the other game played (they are that game's sound, read by the wrong game): it keeps its own last from before it was set aside, or with none yet every fact set, so every PC's copy answers its sound questions alike.
47. Guest minigames in MP3's other minigame modes, beyond the Mini-Game Room: wanted, low priority, maybe after launch.
48. Mystery Land's Slow Curse is MP3's slow dice (1 to 3, as MP2's) at the cursed player's next turn, with MP2's text; the players cursed already are left out of the curse's list, not shown greyed as in MP2.
49. Horror Land's day and night are MP2's clock (two rounds each, turned at a round's end, by a ? space, the Mansion's lamp or the dance), with MP2's night background swapped in under a fade. Big Boo steals coins from every rival, each in turn with MP3's Boo's mash (A pressed fast keeps coins back), for 15 coins; a Star from each rival who has one costs 150.
50. A computer player's choice in a guest board's own event is the guest's own rule, read from its code: MP2's decision tables (their first passing row, its chance drawn as MP2 draws it, an easy computer's beside the others'), MP1's tables and rules alike. A test the guest never passes stays never passing, so a choice the guest's computers never make isn't made here either (Mystery Land's curse, the Hootenanny's and the curse's rows for a rival near the Star). The steps a computer has left are MP3's walk's, read where MP2 reads its own.
51. At a party's end on a guest board, MP3's Results screen shows that board's own picture at its top left, where MP3 put its own board's (Chilly Waters' for every guest board): the guest's board-select thumbnail, in a frame in its game's colour (MP1's orange, MP2's green), drawn by `combined_results_picture`. MP3's boards keep MP3's own.

## Open questions

- What MP2's explanation and results screens should look like in the end (19).
- Whether the Bowser Bomb, and other items off their own game's boards, get a new effect there (29); if one does, more should.
