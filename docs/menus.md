# Menus with room for every board and minigame (work in progress: findings, no code yet)

What MP3's own menus are made of, and the design picked for growing them (MP3's own menus, not launcher screens, so it
reads as one game). Decided with Alek: MP1's and MP2's minigames open in the Mini-Game Room the way MP3's do, once each
has come up in a party.

## The Mini-Game Room (mgmode, overlay 0x69, vram 0x801059A0; all asm in the decomp)

- Reached from the Party Mode hub's yellow star (glove word 0x8010F730 = 0xA0; key w from the middle 0xAC), a Yes/No
  whose cursor starts on No (left, then A), then MP3's party setup (0x78), then mgmode with omovlevtno (0x800A1764) 0x14.
  A frame-dump plan that gets there: A (Space) every 1.5 s until omovl (0x800CE200) is 0x69, from the setup.
- It is Toad's library: 7 shelves, one per kind (D_801191E4[cat] is the kind; green 4P has 20 books, red 10, and so on;
  the grey one is kind 7's 3 specials). Each book is an object of the room's HMF model (D_801192D8 names each shelf's
  object), so a shelf has a FIXED number of books. func_801076B0 colours them by adding to the books' vertex texture
  coordinates: +0xE00 for an empty/locked entry (0xFF), else D_801192F4[kind] << 9. Book positions (centroids) go to
  D_8011AA80 + cat*300 (25 Vecs per shelf).
- List builder func_8010A8E4(mode): for i < 0x47 over MP3's table D_800A6D40 (0x14 each: s32 overlay at +0 (0x70 or -1
  empty), u8 kind +4, u16 picture +6, bit15 a group flag, &0x7FF the HVQ). mode != 0 skips 0x1B, 0x08, 0x10. Unlocked
  (GWMgUnlockCheck(i)) ? i : 0xFF goes into D_8011B6B0[kind*25 + n] (u8, 25 per kind), lengths D_8011B940[8] (s16),
  unlocked counts D_8011B928[8], total D_8011B80A/D_8011B77A; then kinds 0-6 are reordered group-flag first
  (D_8011A8C8 / D_8011A970, counts D_8011A968 / D_8011AA10). Kind 7: 0x41 (flag 0x1E), 0x46 (counts 20/10/10/8/10/6
  reached), 0x47 (flag 0x1F); D_8011B94E = 3.
- Shelf selection func_801090C4(cat) (0xB4C bytes): projects each book (Hu3DCam3DToScreen) into D_8011AA18, moves the
  glove with func_801182DC(stick x, y) (nearest book that way, -1 none), shows the book under it: picture
  func_80116C18(pic & 0x7FF), name message 0x4700+idx and blurb D_80119200[idx] (func_8005B6BC / func_8005B43C), or
  message 0x4401 for an empty one. An entry is valid when != 0xFF && < 0x48, checked inline. A (0x8000 in
  D_800D5558[pad]) sets GwPlayer, kinds 1/2 go through func_8010A148/func_8010A5F0 (teams), then minigame_index = idx+1,
  omOvlHisChg(0, 0x69, 1, 0x84), mgenter 0x68 evt 1, instructions 0x70, back to mgmode evt 1.
- Unlocks: GwCommon.mgUnlock 0x800CC0DE (9 bytes, 71 bits); GWMgUnlockSet 0x80035B2C (set by inst's func_801059A0 with
  minigame_index-1), Check 0x80035BD8. Records: 10 u16 at 0x800CC0CA, GWMgRecordSet/Get 0x80035C20/0x80035C6C.
  GwCommon is packed: guest unlocks need storage of their own (a host-side file per save file, through natives).
- Every overlay symbol is in lib/mario-party-3-recomp/syms/*.toml, so a patch can name them all.

## Design (decided, not built)

1. A catalogue of the three games' minigames by kind (MP2's names are in mp3-patches/roulette.c's pools).
2. RECOMP_PATCH func_8010A8E4 in C: per kind, one list of all three games' entries (MP3 index, or guest game + id) with
   its unlock state; a shelf shows a PAGE of as many entries as it has books, and page turns (the stick past the last
   book, or Z/R) refill D_8011B6B0's window and recolour the books (undo the old texture offset, add the new).
3. RECOMP_PATCH func_801090C4 in C: guest entries' name (a raw string message), picture (none yet: the look is card
   17963308477620000's) and start: a native tells src/combined.cpp which guest minigame the instructions trip (0x70
   from mgenter, not only boardcall) plays, and it comes back to mgmode evt 1.
4. Guest unlocks set when a guest minigame is played in a party (the roulette's landing), kept by the host per save.
5. Board select (msetup 0x78, func_80113ED4 is C in the decomp; 5 or 6 boards, D_8011AA45 the pick, the commit at
   0x80108274 writes 0x800CD059 and goes to 0x47; D_80101B40_shared_board maps board to overlay): a registry of every
   board built, hidden until built; it picks a guest board through a native that src/boards.cpp's `chosen` (card
   17963308190870000's, not landed) reads.

Natives 0x8F000F00/04 are roulette.c's and 0x8F000F08/0C boards.c's (unlanded); this work would take 0x8F000F10 on.
