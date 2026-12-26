# Menus with room for every board and minigame (the Mini-Game Room and board select, both built)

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
  (`pages_make`). L and R flip, with the pages' tabs under the shelf naming the games and the page (a dot for each of
  the game's pages), shown only when the shelf has more than one page (the look below). A shelf remembers its page for the next visit and for the way back
  from a minigame. The guests' lists are mp3-patches/roulette.c's pools (MP2's six kinds, MP1's 4P, 1 vs 3 and
  2 vs 2, and its 1-player ones on the Item shelf), so the roulette and the room show the same names. MP3's grey shelf
  (kind 7, its specials) has no guests' page.
- **Books.** A page refills `D_8011B6B0[kind]` (an open guest book as 0x80+n, its n in the page's pool; 0xFF a closed
  or missing one), the glove's lock marks (`D_8011B630`) and the books' colours (`books_colour`: the texture-coordinate
  offsets func_801076B0 adds, undone and redone per book). A guest book's window is laid out as MP3's own: a
  picture of the minigame, its name in green and its rules beside it (Guest books' windows, below). The shelf's hover text (func_80108CF4) counts the guests' open and all books
  with MP3's ("You can play all 16 of the Duel Mini-Games").
- **Playing one.** A on a guest book goes the way MP3's own do (teams screen for 1 vs 3 and 2 vs 2, the View/Skip
  Rules prompt, mgenter 0x68), with MP3's first minigame of the shelf's type as minigame_index, a stand-in, and the
  native `combined_room_play(game, id)` (0x8F000F84) telling src/combined.cpp the guest's pick. At
  mgenter's goto to the stand-in (its instructions 0x70, or itself), `__wrap_mp_survey_goto` calls `room_play`, which
  hands the trip to the guest game as a party's minigame goes (the room's teams; an Item one the first player's, a
  Duel the first two players'; Skip Rules sets the field Hide Mini-Game Explanations does, 0x800CD06B, and either way
  the guest's own skip flag follows it) and, when it parks again, sends MP3 to mgenter's entry in the overlay history
  (0x68, event 0), as after MP3's own: "Want to play again?". Nothing is paid: the room's players are not a party's. A
  record is kept, as below.
- **Playing it again.** That screen is MP3's (`func_80106294_mgenter`), its two buttons too: A leaves for the stand-in
  itself, which `room_play` takes to the guest again, its rules skipped (mgenter sets 0x800CD06B there, as for MP3's
  own), and B goes back to the room (0x69, event 1). `mp3-patches/play_again.c` makes it the guest's: its name in the
  same lettering and the picture its book has, or its game's logo where it has none. The native `combined_room_guest()`
  (0x8F000FC4) answers which guest's minigame it is, 0 for MP3's own, whose screen is as it was.
- **Unlocks.** A guest's minigame opens in the room once it has come up in a party: the party path calls
  `minigame_played`, which keeps "MP2 0x25"-style lines in `played_minigames.txt` in the program's settings folder
  (MP3's own unlocks stay in its save; GwCommon is packed, with no room for 100 more bits). The native
  `combined_room_unlocked(game, id)` (0x8F000F80) answers 1 open, 0 not yet, -1 when that guest game is not there
  (then its pages are left out). `COMBINED_ROOM_ALL=1` opens them all, for a test.
  In an online match the room goes by the host's list and save, and no player's save is written. What comes up in the
  match's party still goes in each player's own `played_minigames.txt`: a guest's as offline, and MP3's own as "MP3
  0x12" lines (its unlock bit), noted as MP3 leaves for its explanation (`mp3_minigame_played`). `mp3_unlocks` sets
  those bits in `GwCommon.mgUnlock` at every overlay change, so MP3 has them as its own and saves them itself. One
  picked in the room (from mgenter) opens nothing.
  A book not open yet is grey and its window says so ("??? Not played yet..."): MP3's own text for a locked book,
  message 0x4401, is another minigame's blurb, as MP3's glove never stops on one. Text written for MP3 uses its own
  codes for punctuation (? 0xC3, . 0x85, ! 0xC2, comma 0x82, ' 0x5C): an ASCII ? or . crashes its text.
- **Records.** A guest's minigame that keeps a record in its own game keeps it here: MP1's 8 u16s at 0x800ED102
  (GwCommon's mgRecord: 0 Bobsled Run, 1-2 Slot Car Derby's courses, 3 Handcar Havoc, 4 the Mini-Game House's toy,
  5-7 Bumper Ball Maze 1-3, in frames) and MP2's 13 at 0x800F8C62 (1 Bobsled Run, 2 Handcar Havoc, 3 Sky Pilots,
  4 Mecha-Marathon, 5-7 Slot Car Derby's courses, 8-12 Driver's Ed's; frames, but Mecha-Marathon's yards in the high
  byte and hundredths in the low). src/combined.cpp's `records` writes the kept ones into the guest's array before
  each of its minigames (a party's or the room's) and reads it back when it is over, so the guest's own code compares,
  shows NEW RECORD and sets one as in its own game; the changed ones go into `minigame_records.txt` ("MP2 4 7736"
  lines) beside `played_minigames.txt`. A slot never set is the guest's own default. The book's window shows it after
  the name through the native `combined_room_record(game, id, text)` (0x8F000F8C), which writes it in
  MP3's records' style (M'SS"hh, or yards with MP3's . 0x85) and answers 0 for a minigame with none.
- **Guest books' windows.** src/room_books.cpp, with two natives. `combined_room_rules(game, id, beside, text)`
  (0x8F000FB0) writes what to do in the minigame, the guest's own words from its ROM: MP2's by the table of message ids
  at ROM 0x3BC8B0 (four u16s a minigame, from 1, the first its rules), MP1's as message 0x2E8 + the minigame, and MP2's
  Duels' from the windows they open with (messages 0x219 to 0x224), as the table has only a placeholder for those.
  They are wrapped by MP3's font widths (a byte a character at 0x800A2194) to 160 pixels, the width of MP3's own books'
  widest line, in the four lines below the name; where they are longer (12 of the 115), the sentences past the fourth
  line are left out. `combined_room_picture(game, id, dst)` (0x8F000FAC) writes the picture, in MP3's preview format
  (128x96, RGBA5551), into the next of the preview's three buffers (0x8011B654), as func_80116C18 does its own.
  Neither ROM has a picture of its minigames, so the program takes them on the player's PC: while a guest's minigame
  runs, in a party or from the room, `frame_hook` shrinks the framebuffer in RDRAM every two seconds, past 16
  seconds every four, past 32 every eight and so on (RT64 leaves its frames out of RDRAM, so
  `runtime-patches/renderer.patch` lets it copy the six frames before each, some milliseconds more a frame on a busy
  PC), and at its end the one nearest its middle with something to see is kept in `minigame_pictures/mp2-46.bin` (game and minigame) in
  the program's settings folder. Each play's takes the last one's place, and a
  practice's are dropped as its rules come back (they have its "QUIT" in them). A minigame that has no picture yet (last
  played before the program took them) shows its name and rules across the whole window. In an online match no guest
  book shows a picture: the room is part of the match, the same on every PC, and the pictures are each player's own.
  None is taken in one either: the copied frames are each PC's own, in memory the match compares between the PCs.
  One of the easy set (roulette.c's `easy`, the lists a party's Mini-Game option draws from) has MP3's "EASY SET" along
  its picture's bottom edge, the sprite MP3's own easy books show, and none where it has no picture to be on.
- **The castle's computers.** The two in MP3's Peach's Castle (its option overlay, 0x7B) have a page for each game,
  MP3's shown first: L and R turn them, with the logo tabs on the sheet's lower edge.
  `mp3-patches/records.c` replaces MP3's two screens (`func_80107F50_option`, the red one's minigame records, and
  `func_8010C3E4_option`, the green one's Battle Royal boards) with the same ones written out in C. A guest's lines on
  the red one are its minigames that keep a record, from the two natives above, question marks until the minigame has
  come up. Its boards on the green one are board select's, the stick turning them, their games played and wins by
  character from `combined_board_counts(guest, counts)` (0x8F000FB8). MP3's save counts its own boards only, so
  src/board_records.cpp keeps the guests' in `board_records.txt` in the program's settings folder
  ("mp2-horror-land 3 1 0 0 2 0 0 0 0" a line: the games, then each character's wins, 0 to 99), counted as a party ends
  (`party_over` in `mp3-patches/boards.c`, `combined_board_count(guest, chr)`, 0x8F000FB4). Before, a guest board's
  games were counted in MP3's save as its host's, Chilly Waters, and those stay there. In an online match the counts
  are the host's, sent with its other files, and no other player's are written. The green one's Duel Map sheet is MP3's
  own, with Backtrack's page from the start (`mp3-patches/records.c`'s `_CheckFlag`).
- **The castle's Sound Room.** Toad's Music Box and the Parrot Box, in the same castle, have pages for each game too,
  MP3's shown first and as they were (what they hide until it is won still hidden): L and R turn the games, with the
  logo tabs over the list, and left and right the shown game's pages. `mp3-patches/music_room.c` replaces
  MP3's two screens (`func_8010F138_option` and `func_8010E8E0_option`) with one written out in C. A guest's pages are
  its own Option House's lists, all open from the start (`src/music_room.cpp`, read through `combined_music_room(which,
  page, out)`, 0x8F000FC0): MP2's Orange Play List (57 songs) and Blue Play List (105 sounds) with its own titles and
  names, MP1's Juke Box (45 songs, in its shop's order, nine to a page) and its Talking Parrot's 49 voices, which it
  has no names for, so they are named as MP2 names its own. The songs and sounds are merged into MP3's banks with the
  guest boards' (`merge_music` and `merge_sfx`, `docs/boards.md`), so MP3's own driver plays them.
- **The Millennium Star's suggestion.** Spoken to in the Party Mode hub (modesel, omovl 0x77), he suggests a map and then,
  when one character alone has the most wins there, names that character. MP3 draws one of eleven of its maps (never
  Waluigi's Island), all in `func_8010CD00_modesel`. `mp3-patches/star_suggestion.c` replaces the small functions
  that one calls for it: board select's guest boards are drawn with MP3's, each with the same chance, named as board
  select names them and with their own wins (`combined_board_counts`). A guest without its ROM is never named. With MP1's
  longest names the most-wins message says "wins" for "victories", which has no room there.
- **File select's suspended party.** A file's Party Mode panel names the board of its suspended party with a picture,
  one for each of MP3's six boards by `GwSystem.current_board_index`, which is Chilly Waters' for every guest board.
  `mp3-patches/file_select.c` keeps each file's guest board as file select unpacks its party (`GUEST_SAVE_BYTE`,
  `docs/boards.md`) and puts that board's name in the picture's place: `combined_board_name_picture(guest, dst)`
  (0x8F000FBC, `src/panel_names.h`) puts it together from the letters of MP3's own name pictures, read from the
  player's ROM, spaced as MP3's are (its own six names come out of it pixel for pixel; the J, in none of them, is the U
  without its left stroke). MP1's names but Eternal Star's are wider than the panel and take two lines, the turns
  moved down 3. A party saved before the byte was kept still says Chilly Waters. A suspended duel is MP3's own.
- **Testing.** A frame-dump plan: OR in MP3's unlocks (`0x800CC0DC 0x0000FFFF`, `0x800CC0E0 0xFFFFFFFF`,
  `0x800CC0E4 0xFFFFFF00`), into the room from the hub (w, A, a, A), then wait for omovl 0x69 and press A about 15
  times at 1.2-1.5 s: Toad's welcome, "Free-Play Information", the shelves (glove on the Duel shelf), the shelf's
  books. R there flips; d before the shelf is picked moves to the 4-player one. `COMBINED_GOTO_TRACE=1` prints MP3's
  every overlay change. A guest's Duel shows its own rules and waits for Start (Enter), at MP2's omovl
  (0x800FA63C) = 0x3F.

## Board select

Decided with Alek: three pages to flip between with the shoulder buttons, one per game, each with all of that game's
boards, titled with the game, preferably its logo read from that game's ROM. Built: mp3-patches/board_select.c and
src/boards.cpp (docs/boards.md's Board select). Its pages are named by the tabs at the top (the look below).

What MP3's is made of: msetup 0x78, func_80113ED4 is C in the decomp; 5 or 6 boards (always 6 here), D_8011AA45 the pick, the commit
at 0x80108274 writes 0x800CD059 and goes to 0x47; D_80101B40_shared_board maps board to overlay.

## The look: page tabs and each game's colour

Decision 45's menus D. Board select's and the Mini-Game Room's pages are named by a strip of tabs in place of a window
("L logo R"): the page's game's logo on a big lit tab in the middle (cream, a gold edge), the page before's and the page
after's on small dim ones either side (with two pages, the other where it is in their order), and the L and R buttons'
badges at the ends. In the room, a game with more than one page has a dot under its logo for each, the page shown's
filled. `src/logos.cpp`'s `combined_logo_tab(kind, dst, look, detail)` (0x8F000F6C) draws each tab or badge as an MP3
sprite file, the logo read from its game's ROM (as `combined_logo`, 0x8F000F14), and `mp3-patches/logo_title.c`'s
`logo_tabs_show` makes them one sprite group, each twice as fine as the game's pixels (one picture of the whole strip
would not fit the temp heap). If the lit tab can't be made, the screens show the old window with the game's name.

Each game's pages take its colour: MP1's orange, MP2's green, MP3's blue as MP3 has it. Board select's backdrop is a
model, MP3's file 0x14/4, a 64x64 4-bit texture with 16 colours (its FORM's PAL1). `mp3-patches/boards.c`'s
`func_8000B108_main` hands the file to `combined_menu_colour(game, form)` (0x8F000F68) before the model is made, which
reads its palette; the first call after finds the loader's RGBA16 copy of it in RDRAM by its colours, and each page
turned writes it with the blues and purples (hue 200 to 300, not grey) turned to the game's hue, their saturation
and value kept. A copy is written only while it still holds what was written last, so a screen gone is never written
to. Leaving board select, a board picked or B, turns it back to MP3's: the setup's other steps are MP3's own.

## Party setup: a board's own game's options

On an MP1 board the party has MP1's options (decision 37): the Event Block and the Speed and Slow blocks, the Warp,
Plus and Minus blocks, all on by default (MP1's No Koopa and No Boo are left out). MP1 switches them in its village's
item room; here they stay rows in MP3's choice window, so the setup reads as MP3's. They are kept in the party's
`boardData` (`mp3-patches/boards.c`'s `MP1_OPTIONS`, from `GuestBoard`'s `options`, which `src/boards.cpp`'s `mp1_options`
fills) and played as docs/boards.md's "MP1's party options" says.

MP3's Mini-Game option (all of them, or its easier set, flag 0x20) holds for the guests' minigames too: `mp3-patches/roulette.c`
marks each of MP1's and MP2's as in the easier set or not, and draws again when the set is on and the pick isn't in it.

They are rows on the party's setup, after Bonus, only where the board picked is an MP1 board. MP3 asks its rules one
at a time (msetup, overlay 0x78: the number of turns, the Mini-Game option, Bonus, each a step of
`func_80107FB4_msetup`'s table), so `mp3-patches/mp1_options.c` patches Bonus's step (`func_80107E48_msetup`) to ask
them after it: Tumble says "Choose this board's Mario Party options.", and an MP3 window beside him lists the six,
each with On or Off, and OK. A on a row turns it on or off, OK goes on to MP3's "Are these settings OK?", B goes back
to Bonus. On MP2's and MP3's boards there are no rows: Bonus goes straight to "Are these settings OK?". The rows keep
their choice in `src/boards.cpp` (`combined_mp1_options`, 0x8F000F78), which `mp1_options` starts from, and the
board's `MB1_SaveInit` reads the board's data again (board select read it before the rows), so the party's
`boardData` has it. A test's `COMBINED_MP1_OPTIONS` still applies over it (docs/boards.md's Testing a board).
