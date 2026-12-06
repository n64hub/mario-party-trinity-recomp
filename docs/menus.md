# Menus with room for every board and minigame (the Mini-Game Room built; board select to come)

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
- Every overlay symbol is in lib/mario-party-3-recomp/syms/*.toml, so a patch can name them## The Mini-Game Room with the guests' minigames (built)

`mp3-patches/minigame_room.c` replaces two of mgmode's functions; `src/combined.cpp` plays what it picks.

- **Pages.** A shelf's books are fixed (its model's objects), so each shelf pages: page 1 is MP3's books as MP3 fills
  them, then MP2's minigames of the shelf's kind, then MP1's, each game's run cut into pages of the shelf's book count
  (`pages_make`). L and R flip, with a window under the shelf naming the game and the page ("Mario Party 2  1 of 2",
  shown only when the shelf has more than one page). A shelf remembers its page for the next visit and for the way back
  from a minigame. The guests' lists are mp3-patches/roulette.c's pools (MP2's six kinds, MP1's 4P, 1 vs 3 and
  2 vs 2: MP1's 1-player ones have no shelf), so the roulette and the room show the same names. MP3's grey shelf
  (kind 7, its specials) has no guests' page.
- **Books.** A page refills `D_8011B6B0[kind]` (an open guest book as 0x80+n, its n in the page's pool; 0xFF a closed
  or missing one), the glove's lock marks (`D_8011B630`) and the books' colours (`books_colour`: the texture-coordinate
  offsets func_801076B0 adds, undone and redone per book). A guest book shows its name in green with "From Mario
  Party N" below it, and no picture. The shelf's hover text (func_80108CF4) counts the guests' open and all books
  with MP3's ("You can play all 16 of the Duel Mini-Games").
- **Playing one.** A on a guest book goes the way MP3's own do (teams screen for 1 vs 3 and 2 vs 2, the View/Skip
  Rules prompt, mgenter 0x68), with MP3's first minigame of the shelf's type as minigame_index, a stand-in, and the
  native `combined_room_play(game, id, skip_rules)` (0x8F000F84) telling src/combined.cpp the guest's pick. At
  mgenter's goto to the stand-in (its instructions 0x70, or itself), `__wrap_mp_survey_goto` calls `room_play`, which
  hands the trip to the guest game as a party's minigame goes (the room's teams; an Item one the first player's, a
  Duel the first two players'; Skip Rules sets the guest's own skip flag) and, when it parks again, sends MP3 back to
  the room's entry in the overlay history (0x69, event 1), as after MP3's own. Nothing is paid or recorded: the room's
  players are not a party's.
- **Unlocks.** A guest's minigame opens in the room once it has come up in a party: the party path calls
  `minigame_played`, which keeps "MP2 0x25"-style lines in `played_minigames.txt` in the program's settings folder
  (MP3's own unlocks stay in its save; GwCommon is packed, with no room for 100 more bits). The native
  `combined_room_unlocked(game, id)` (0x8F000F80) answers 1 open, 0 not yet, -1 when that guest game is not there
  (then its pages are left out). `COMBINED_ROOM_ALL=1` opens them all, for a test.
  A book not open yet is grey and its window says so ("??? Not played yet..."): MP3's own text for a locked book,
  message 0x4401, is another minigame's blurb, as MP3's glove never stops on one. Text written for MP3 uses its own
  codes for punctuation (? 0xC3, . 0x85, ! 0xC2, comma 0x82, ' 0x5C): an ASCII ? or . crashes its text.
- **Records.** The guests' minigames keep no records in the room: MP3's records are its own minigames' 10 u16s in
  GwCommon, and the guests' own record screens are not part of this.
- **Testing.** A frame-dump plan: OR in MP3's unlocks (`0x800CC0DC 0x0000FFFF`, `0x800CC0E0 0xFFFFFFFF`,
  `0x800CC0E4 0xFFFFFF00`), into the room from the hub (w, A, a, A), then wait for omovl 0x69 and press A about 15
  times at 1.2-1.5 s: Toad's welcome, "Free-Play Information", the shelves (glove on the Duel shelf), the shelf's
  books. R there flips; d before the shelf is picked moves to the 4-player one. `COMBINED_GOTO_TRACE=1` prints MP3's
  every overlay change. A guest's Duel shows its own rules and waits for Start (Enter), at MP2's omovl
  (0x800FA63C) = 0x3F.

## Board select (to do)

Decided with Alek: three pages to flip between with the shoulder buttons, one per game, each with all of that game's
boards (MP1's 8, MP2's 6, MP3's 6) and titled with the game, preferably its logo read from that game's ROM. It replaces
today's R flip to MP2's boards (src/boards.cpp, mp3-patches/boards.c), and shows each guest board's own picture (MP1's
in its dir 9, files 17-24; MP2's in dir 9, files 30-35; MP1's texts in its strings 652-660). A board not yet rebuilt
in MP3 stays unpickable on its page. The Duel board select stays MP3's.

What MP3's is made of: msetup 0x78, func_80113ED4 is C in the decomp; 5 or 6 boards, D_8011AA45 the pick, the commit
at 0x80108274 writes 0x800CD059 and goes to 0x47; D_80101B40_shared_board maps board to overlay.
