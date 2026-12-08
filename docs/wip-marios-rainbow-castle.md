# WIP: Mario's Rainbow Castle decode notes (card 17965656366480000)

Hand-over notes. No code is written yet. Delete this file once the board's section is in docs/boards.md.

## MP1's overlay table

The table is in MP1's US ROM at 0xC2874. It has 9 words per entry: rom start, rom end, vram, text start/end, data
start/end, bss start/end.

- 0x3B, this board: ROM 0x24FA80-0x2518D0, vram 0x800F65E0. Text ends at 0x800F7F60, data at 0x800F8430, bss at
  0x800F8460. Board file 74, background 47.
- 0x56, the Toad/Bowser swap: ROM 0x293260-0x293A70.
- 0x57, the castle top's Star or Bowser: ROM 0x293A70-0x295450. Its text ids and entry meanings are not read yet.
- The ROM is at `~/rush2049/pages-mp1/rom.z64` on helga.

## BoardEntry (planned)

- `{ "mp1-marios-rainbow-castle", G_MP1, 0x24FA80, 0x800F65E0, 74, 47, ...}`
- table_refs (lui/addiu offsets): `{0x0690,0x0698}` main (0x800F8390), `{0x06AC,0x06B4}` Koopa (0x800F8410),
  `{0x06C8,0x06D0}` Boo (0x800F8420), `{0,0}`.
- boo_fn 0x800F7E60 (Boo at space 59; it calls omOvlCallEx(101,0,1)). The boos_at offset is not found yet.
- star_fn 0, with star_places {60}, like Yoshi's: the Star is bought in the castle-top event.
- music 0xFFFF. Use board number 7 (`mp1-marios-rainbow-castle`, already in mp1_names). Traces from 53 up: Luigi's
  unlanded branch uses 47-52.

## Main event table

| Space(s) | Activation | Routine | Meaning |
|---|---|---|---|
| 14, 52 | act3 | 800F7E94 | Chance Time (omOvlCallEx(1,0,5)). Already handled by the space types; leave it unmapped. |
| 61 | act1 | 800F71B4 | Fork: paths 1/2 |
| 62 | act1 | 800F72E0 | Fork: paths 4/5 |
| 63 | act1 | 800F7C04 | Merge to path 0, place 1 |
| 23, 25 | act1 | 800F72BC | Merge to path 3, place 0 |
| 44, 48 | act1 | 800F73E8 | Merge to path 6 |
| 60 | act1 | 800F7430 | Castle top (below) |
| 60 | act2 | 800F7774 | After the overlay: flies the player down to space 58 (chain 8, place 0). Leave it out and do this inside the act1 port. |
| 54, 24, 35, 43, 50 | act3 | 800F740C | ? spaces: omOvlCallEx(0x56,0,4), the Toad/Bowser swap (make it a guest_happening) |

- Koopa table: space 63 has 800F7C04 (the merge again) and 800F7E2C, Koopa at the start, which maps to GuestMp1Koopa.
  Check that the duplicate MERGE at 63 is harmless.
- Boo table: space 59 has 800F7E60, which is boo_fn.

## Forks: MP1's shape, for is_split (src/boards.cpp is MP2-only now)

- The word at +0 is 0x27BDFFD8, at +0x14 0x2404FFFF and at +0x18 0x2405FFFF.
- At +0xD8 is `li a1,LEFT` (0x2405xxxx, choice 0), at +0xDC `li a1,RIGHT`, and at +0xE0 `jal 0x8004D844`.

## Castle top (800F7430)

1. The player walks the hidden spaces 2, 3, 4, and object D_800F8430 moves along. The player is put on chain 7,
   place 0.
2. GwCommon+0x54 (0x800ED154) is the Toad/Bowser state. It is cleared at the party's start (800F6ABC) and toggled by
   overlay 0x56.
   - When it is 0, the routine calls omOvlCallEx(0x57,0,2): Toad's Star.
   - Otherwise it calls 0x800587BC(0x57,0,3,1): Bowser.
3. Port plan, one OWN event (MrcCastleTop):
   - Toad there: MB1Ev_StarMasu.
   - Bowser there: MP1's scene 0x57 entry 3. combined_mp1_scene (src/combined.cpp) accepts only named overlays, at
     event 0, so it needs 0x57 and an entry parameter.
   - Then fly the player down to space 58 and MBMoveNextMasuSet(-1, 8, 0).
4. Keep the state in boardData byte 14 or 16 (both are free).

## Swap (overlay 0x56, from alekbat's notes)

- A turntable at (0,-190,-500) with radius 200 spins Toad (model 108) and Bowser 180 degrees.
- Sounds: 226, 1131/1127, 228, 1126/1130.

## Spaces

| Kind | Spaces |
|---|---|
| Mushroom | 6, 41 |
| Chance | 14, 52 |
| Bowser | 22, 53 |
| Mini-Game | 20, 30, 39, 47 |
| Start | 58 |
| Boo | 59 |
| Castle top | 60 |

- Spaces 0-4 are the top's hidden path.
- Chain 7 is [4]; chain 8 is [58, 63].

## Not read yet

- 800F6ABC/800F6B2C, the setup: models, Toad's and Bowser's stands.
- Overlay 0x57's entries and the text ids of overlays 0x56 and 0x57.

## Template

Yoshi's section in mp3-patches/boards.c: YtiPlace, yti_star_set, yti_happening, yoshi_island_setup. Mapping goes in
guest_own_event, and the setup dispatch in guest_object_setup.
