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

- **Pages.** A shelf's books are fixed (its model's objects), so each shelf pages: MP1's minigames of the shelf's kind,
  then MP2's, each game's run cut into pages of the shelf's book count, then MP3's books as MP3 fills them
  (`pages_make`). L or Z and R flip, with the pages' tabs under the shelf naming the games and the page (a dot for each of
  the game's pages), shown only when the shelf has more than one page (the look below). A shelf remembers its page for the next visit and for the way back
  from a minigame; with no book open on that page it opens at its first page with one, as on a new save, where the
  ??? shelf has only Driver's Ed's. The guests' lists are mp3-patches/roulette.c's pools (MP2's six kinds, MP1's 4P, 1 vs 3 and
  2 vs 2, and its 1-player ones on the Item shelf), so the roulette and the room show the same names. They are in ID order
  but for MP2's Rainbow Run and Dungeon Dash and MP1's Slot Car Derby, last of their kind as in those games' own rooms
  (#718; roulette.c has where their code does it). MP1's Slot Car Derby is two books in the room, one for each track, as
  in MP1's Mini-Game House (`mp1_room_pool`: 0x06 and 0x08, where a party's 0x25 tosses a coin; `room_play` plays 0x25
  on the book's track). MP3's grey ??? shelf
  (kind 7, its three secrets) has the guests' secrets (decision 112), which are the ends of their Item lists
  (`guest_pool`, `MP2_SECRET`, `MP1_SECRET`) and not on the Item shelf: Driver's Ed's five courses on two pages, and Bumper
  Ball Maze 1-3 on one. An Item minigame of MP3's stands in for them (`stand_in`). Driver's Ed's courses are five the
  roulette never draws (`mp2_room_pool`): MP2's 0x39, one player, a type of its own (5) that MP2 plays from its
  Mini-Game modes alone. Each is a book, 0x50 + the course, as MP1's Bumper Ball Maze is three; `room_play` turns it
  into 0x39 and its course, written to 0x800CAFEE where MP2's own course menu leaves it (its explanation, 0x60, hands
  it on to 0x800FA656, the minigame's).
- **Which type.** Ten of MP2's minigames come in types (stages, courses, songs: `mp2::types`), and from the room MP2
  asks which on its own screen, overlay 0x5E, before the rules and with Skip Rules as well (#1065). `room_play` sends
  MP2 there first (`Minigame::choose`) with the minigame at 0x800F93C8; A leaves the type at 0x800CAFEE and goes on to
  the explanation, where `mp2_goto_hook` keeps it for Play again, which doesn't ask, and B goes back to the room's
  shelf with nothing played (`cancelled`). The hook puts MP2's overlay history back as it was, or each visit would fill
  a place of its twelve. In a party the type is random, as in MP2's.
- **A page with fewer minigames than books.** A guest game's last page seldom fills the shelf (MP2's second 1 vs 3 page
  has one minigame for ten books). The places left over have no book: `books_place` puts a face's corners all in one
  place in each of the model's vertex buffers, and back from the model's own copy of them (hmf + 0x40) when a page
  fills the place again, MP3's always when the shelf is left. The glove can't go there, and a page turned under it, or
  the shelf opened, puts it on the page's last book (`page_glove`). They were grey books like the closed ones, whose
  window stayed empty.
- **Books.** A page refills `D_8011B6B0[kind]` (an open guest book as 0x80+n, its n in the page's pool; 0xFF a closed
  one or none), the glove's lock marks (`D_8011B630`) and the books' colours (`books_colour`: the texture-coordinate
  offsets func_801076B0 adds, undone and redone per book). MP3 has the ??? shelf's first book apart, Stardust Battle's:
  +0x1000, brown, and pulled out or picked a brown model of its own (D_8011B8B6[7], in func_80109C10 and func_80109DBC,
  by shelf 6 and book 0 alone). A guest's book there has the shelf's yellow and, for those two calls, the shelf's own
  model in that slot (`book_colour`, `secret_model`; #796). A guest book's window is laid out as MP3's own: a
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
  (then its pages are left out). `COMBINED_ROOM_ALL=1` opens them all, for a test. Driver's Ed's courses, which no
  party can bring up, answer 1 from the start (decision 71), and are never in the file. MP3 lets a shelf be picked only
  with a minigame of its own open on it, so on a new save they could not be reached: `func_80108DDC` is written out in
  C too and asks for one of any game's. The mode select lets nobody into the room itself without one of MP3's either
  (its `func_8010CD00` asks `GWMgUnlockCheck` of 0 to 0x47, and says there are none to play), so `GWMgUnlockCheck`
  answers its last question, a bit that is no minigame's, for the guests' minigames.
  In an online match the room goes by the host's list and save, and no player's save is written. What comes up in the
  match's party still goes in each player's own `played_minigames.txt`: a guest's as offline, and MP3's own as "MP3
  0x12" lines (its unlock bit), noted as MP3 leaves for its explanation (`mp3_minigame_played`). `mp3_unlocks` sets
  those bits in `GwCommon.mgUnlock` at every overlay change, so MP3 has them as its own and saves them itself. One
  picked in the room (from mgenter) opens nothing.
  A book not open yet, a guest's or MP3's own, is grey and its window says so ("??? Not played yet..."): MP3's own text
  for a locked book, message 0x4401, is another minigame's blurb, as MP3's glove never stops on one. A page turned
  under the glove does. That window is the online match's now: offline the glove stops on a grey book, which is for sale
  (The coin bank, below). Text written for MP3 uses its own
  codes for punctuation (? 0xC3, . 0x85, ! 0xC2, comma 0x82, ' 0x5C): an ASCII ? or . crashes its text.
- **The coin bank.** `src/bank.cpp` keeps it, in `coin_bank.txt` ("coins 523", then "stars 12", each at most 99999) beside
  `played_minigames.txt`, for every save file. A party puts in its four players' coins and 50 for each of their Stars as
  boardresult closes it (`party_over`, `mp3-patches/boards.c`: MP3's boards and the guests', not Story Mode or a duel),
  through `combined_bank_deposit(coins, stars, players%, winner%)` (0x8F000FCC), the last two for the special banks below. As the Results are left, MP2's or MP1's own scene
  shows them going in (`docs/boards.md`, The coin bank's scene); only where neither can play it, a window over the
  ranking tells the party's sum and the bank's until a player's A (`mp3-patches/results.c`). In the room a grey book for sale has the minigame's
  name, the price (`BOOK_PRICE`, 100) and what the bank holds (`combined_bank_coins()`, 0x8F000FC8), and A asks before it
  buys (`combined_bank_buy(game, id, price)`, 0x8F000FD0), which puts it in `played_minigames.txt` as one that came up.
  MP3's list has 0xFF for a locked book, not which minigame it is, so `mp3_index_make` walks MP3's table in the order its
  builder does; where its count or an open book doesn't match, none of MP3's is sold. The ??? shelf's three of MP3's open by
  what was done in the game and are not for sale, and their window says so; MP1's mazes there are sold as on any shelf. In an online match the natives answer -1 and 0: nothing is sold, and
  the scene counts from 0 and the window leaves out what the bank holds, which differs per PC where the game's memory must not. Rewind and Load State
  put the bank and `played_minigames.txt` back together (`KeptRecords`, `src/rewind_state.h`): a party taken back pays in
  once, and a book bought is grey again as its coins return. The Stars are only a count of all that came in
  (`combined_bank_stars()`, 0x8F000FD8): each has already paid its 50 coins, and buying takes none.
- **The bank's costumes.** A on the green computer's bank page opens MP2's five on the same sheet (`shop_page`,
  `mp3-patches/records.c`), and a sixth line there the five board outfits, on a second page: 500 coins each
  (`COSTUME_PRICE`), asked for before they are taken. A bought one is put on at once, A on it takes it off or puts it on
  again, on all eight characters each time; it reads "On" while all eight wear it. A board outfit goes over what each has
  of its own, which is there again when it is taken off. The character select changes one character's, and the party's
  board outfit (below). `coin_bank.txt` keeps them ("costumes 5", a bit each in src/costumes.h's numbers, "wears3 2",
  Yoshi in the wizard's, "party 6", all in Battle Canyon's, and "party -2", all in none, Off; "worn 2", an older file's, is read as everybody's). An outfit is for sale once a party was
  finished on its board (`for_sale`: the guests' counts in `board_records.txt`, MP3's in its save) and reads "Not yet"
  until then; A on it says which board. One bought stays bought. `combined_bank_costumes()` (0x8F000FEC) is what is
  bought, not for sale yet and worn by all, and `combined_bank_costume(costume, price)` (0x8F000FF0) buys, puts on and
  takes off. Without MP2's ROM there are none, and A does nothing there. What wearing one does is in `docs/boards.md`, A
  costume from the coin bank.
- **Outfits and colours on the character select.** MP3's own patch draws them (`patches/skins.c` in
  lib/mario-party-3-recomp): L and R beside the portrait under a cursor and the outfit's name below it, Z in its corner
  for another colour or look, each only where there is something to choose. What there is for a character comes from the
  bank (`combined_bank::offer_looks`, src/bank.cpp): those of MP2's five bought, and the colours bought for them. The
  board outfits are the party's, in the bar over the panel (`mp3-patches/select_bar.c`; decision 116), for which the
  panel and its portraits are 6 pixels lower. Start opens the bar, Start or B closes it, and an outfit stays on as it closes. L
  and R in it go through Custom (each in what they have of their own), Off, always there, which is nobody in anything bought (decision 113),
  and those bought. Z in it turns New Characters on and off: the third row, Toad's, Baby Bowser's and Belltop's, opens
  and closes under the bar, and can't be closed while one of them is picked. While the bar is open the buttons around
  the portraits are not shown. While an outfit is on, L, R and Z do nothing on a portrait and aren't shown (Z still does
  on the third row), and the portraits are in it: each change reads them from the ROM again, and
  `combined_character_file` hands them over dressed (`docs/characters.md`, The characters' colours). A choice is kept at
  once, in `coin_bank.txt`. The Mini-Game Room's select in Party Mode has all of it too (`squares_choices`, decision 136),
  and the room and its minigames wear it (`mp3_room`, src/combined.cpp); Story Mode's room and Duel mode's select have only
  the colours and looks under Z. An online match has none: everybody's characters wear what the host's do.
- **The bank's colours.** Z on the bank page opens Character Colors, a list of the eight characters, in the character
  select's order, on two pages of the same sheet (`colours_page`, `mp3-patches/records.c`), and A on one that
  character's shop, with or without MP2's ROM: Yoshi's ten on two pages, the black and the white one 500 coins
  (`yoshis`), and five on one page for each of the others (`colour_names`), all 200 coins each. B goes back to the list.
  They are bought, put on and taken off as the costumes are, beside whichever of those is worn; off, a character is in
  their own colours. `coin_bank.txt` keeps them ("yoshis 5", a bit each in src/yoshi.cpp's order, and "yoshi 2";
  "colours4 5" and "colour4 2" for the others, by MP3's character number, in the shop's order).
  `combined_bank_colours(chr)` (0x8F000FF8) is what is bought for that character and, from bit 20, the one they have on
  + 1, and `combined_bank_colour(chr, colour, price)` (0x8F000FFC) buys, puts on and takes off. What one does is in
  `docs/characters.md`, The characters' colours.
- **What a shop page sells, on a character.** Beside the costumes, the outfits and the colours stands a box with the
  model in it, idling and turning once in three seconds (`mp3-patches/shop_preview.c`; #676): the character of the page
  in the colour the glove is on, or a costume on each of the eight in turn, in the character select's order, once
  around each (#1161), in the colours they have on. It is what a board would show, the high model, read from the player's own ROMs,
  whether or not it is bought or for sale yet. The sheet steps aside for the box, which goes on a row with nothing to
  show and stays while a page asks whether to buy. The characters' list shows each as they are now. MP3 draws its
  sprites, the sheet among them, after all its 3D, so while the box is up there is a second camera of its own, drawn
  after them, and everything of the castle stays the first's. A costume's file is `combined_shop_costume(character,
  costume, fs)`'s (0x8F001014), none for a character with a skin or a Party Extras one in their place, who wears none;
  `combined_shop_colour(character, colour)` (0x8F001018) gives a character a colour in the files read until it is called
  with -1. A board's outfit is on their face's pictures too, read after the model, from `combined_shop_costume` until the
  same -1.
- **The special banks.** START on the bank page opens four on the same sheet (`specials`, `mp3-patches/records.c`;
  `docs/decisions.md`, 99), bought, put to use and taken out of use as the costumes are, one at a time, the plain bank
  being none of them. What the one the glove is on does is under the list, bought or not (#722). Each works on all a party puts in, its coins and 50 for each Star: MP1's Lucky Box (1000 coins)
  gives 10% more; MP1's Casino Box (1000) stops a light at half, the same or twice as much; the Player Bank (1500)
  gives 16%, 33% or 50% more for two, three or four people; the Winner Bank (1500) gives a person playing alone 4%, 6%,
  8% or 10% more for each Easy, Normal, Hard or Super Hard computer they finished ahead of. All round down. The percents
  are `party_bank`'s (`mp3-patches/boards.c`), the sums `src/bank.cpp`'s. `coin_bank.txt` keeps them ("specials 5", a bit
  each in src/bank.h's order, and "special 2"). `combined_bank_specials()` (0x8F001008) is what is bought and, from bit
  20, the one in use + 1, or -1 without MP1's ROM, whose scene shows what they do: START does nothing there.
  `combined_bank_special(special, price)` (0x8F00100C) buys, puts to use and takes out of use. In an online match
  everyone's party goes by the host's, into each player's own bank. The scene is in `docs/boards.md`, The coin bank's scene.
  Each row has the bank's picture between the glove and the name, and the one the glove is on turns in a small box in the
  sheet's lower right corner, leant a little to who looks, with glints on it (#937): `shop_preview.c`'s box again, with
  a place, a size and colours of its own, and the sheet stays where it is. Both are made from MP1's models as the program
  runs (`src/bank_models.cpp`): its Lucky Box and Casino Box as they are, and its plain box with the cap in the four
  players' colours for the Player Bank, or gold with the crown of its Peach for the Winner Bank.
  `combined_bank_model(special, dst)` (0x8F00101C) is the model's file and `combined_bank_icon(special, dst, size)`
  (0x8F001020) the picture's, as an MP3 sprite. MP3 draws those with no half-clear edges, so the picture's are mixed with
  the sheet's dark green.
- **Records.** A guest's minigame that keeps a record in its own game keeps it here: MP1's 8 u16s at 0x800ED102
  (GwCommon's mgRecord: 0 Bobsled Run, 1-2 Slot Car Derby's courses, 3 Handcar Havoc, 4 the Mini-Game House's toy,
  5-7 Bumper Ball Maze 1-3, in frames, but Slot Car Derby's in thirtieths of a second, MP2's as well) and MP2's 13 at 0x800F8C62 (1 Bobsled Run, 2 Handcar Havoc, 3 Sky Pilots,
  4 Mecha-Marathon, 5-7 Slot Car Derby's courses, 8-12 Driver's Ed's; frames, but Mecha-Marathon's yards in the high
  byte and hundredths in the low, and Driver's Ed's times four hex digits, seconds and hundredths, 0x1234 for 12"34,
  0 none yet, shown as MP2 does, 1'00"00). src/combined.cpp's `records` writes the kept ones into the guest's array before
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
  seconds every four, past 32 every eight and so on, the time it is paused left out, bit 0 of byte 0x4C of the game's
  pause object (MP2's at 0x800FDD98, MP1's at 0x800F3858) saying when (RT64 leaves its frames out of RDRAM, so
  `runtime-patches/renderer.patch` lets it copy the six frames before each, some milliseconds more a frame on a busy
  PC), and at its end the one nearest its middle with something to see is kept in `minigame_pictures/mp2-46.bin` (game and minigame) in
  the program's settings folder. Each play's takes the last one's place, and a
  practice's are dropped as its rules come back (they have its "QUIT" in them). A minigame that has no picture yet (bought
  with coins and not played, last played before the program took them, or Driver's Ed never played) has its game's logo
  in the picture's place (`book_logo_show`, `mp3-patches/minigame_room.c`), in its book's window and beside MP3's "View
  rules before playing this Mini-Game?", whose words keep clear of that place. In an online match no guest
  book shows a picture, so each has the logo: the room is part of the match, the same on every PC, and the pictures are each player's own.
  None is taken in one either: the copied frames are each PC's own, in memory the match compares between the PCs.
  Mini-Game Room Pictures in Game Options (src/settings.cpp) is On unless set. At Show Only no frame is copied and
  no file written, so the files already there stay as they are, and the books and "Want to play again?" show them; a
  minigame with none has its game's logo. Off does the same and shows none either: the logo is in every guest book then,
  and at "Want to play again?".
  One of the easy set (roulette.c's `easy`, the lists a party's Mini-Game option draws from) has MP3's "EASY SET" along
  its picture's bottom edge, the sprite MP3's own easy books show, and under the logo where it has no picture yet.
- **The castle's computers.** The two in MP3's Peach's Castle (its option overlay, 0x7B) have a page for each game,
  MP1's shown first: L or Z and R turn them, with the logo tabs on the sheet's lower edge.
  `mp3-patches/records.c` replaces MP3's two screens (`func_80107F50_option`, the red one's minigame records, and
  `func_8010C3E4_option`, the green one's Battle Royal boards) with the same ones written out in C. A guest's lines on
  the red one are its minigames that keep a record, from the two natives above, question marks until the minigame has
  come up. Its boards on the green one are board select's, the stick turning them, their games played and wins by
  character from `combined_board_counts(guest, counts)` (0x8F000FB8). The Mini-Game Room's own computer ("View Mini-Game
  Records", `func_80107D0C_mgmode`) is the red one's code over again in its own overlay, so both run the same C, with the
  same pages. MP3's save counts its own boards only, so
  src/board_records.cpp keeps the guests' in `board_records.txt` in the program's settings folder
  ("mp2-horror-land 3 1 0 0 2 0 0 0 0" a line: the games, then each character's wins, 0 to 99), counted as a party ends
  (`party_over` in `mp3-patches/boards.c`, `combined_board_count(guest, chr)`, 0x8F000FB4). Before, a guest board's
  games were counted in MP3's save as its host's, Chilly Waters, and those stay there. In an online match the counts
  are the host's, sent with its other files, and no other player's are written. The green one's Duel Map sheet is MP3's
  own, with Backtrack's page from the start (`mp3-patches/records.c`'s `_CheckFlag`). The green one's
  question, MP3's Battle Royal Map or Duel Map, has a third choice below them, Bank (`maps_text_make`,
  `func_8011345C_option`), in a box a line taller while it is asked (`box_lines`: each of a window's three text bitmaps
  has a drawn height of its own, and the box is a picture that is scaled). It opens the coin bank's sheet (`PAGE_BANK`,
  `bank_page`), the green one without its PARTY MODE RESULTS banner (`bank_sheet`), one page with no tabs, where L and R do nothing: its coins, the Stars that came in and what they are
  for, A for the costumes, Z for the characters' colours and START for the special banks it sells. An online match has
  no such choice, since the bank is each PC's own.
- **The castle's Sound Room.** Toad's Music Box and the Parrot Box, in the same castle, have pages for each game too,
  MP1's shown first and MP3's as they were (what they hide until it is won still hidden): L or Z and R turn the games, with the
  logo tabs over the list, and left and right the shown game's pages. `mp3-patches/music_room.c` replaces
  MP3's two screens (`func_8010F138_option` and `func_8010E8E0_option`) with one written out in C. A guest's pages are
  its own Option House's lists, all open from the start (`src/music_room.cpp`, read through `combined_music_room(which,
  page, out)`, 0x8F000FC0): MP2's Orange Play List (57 songs) and Blue Play List (105 sounds) with its own titles and
  names (its characters' titles, in capitals in its ROM, written as the other games' are), MP1's Juke Box (45 songs, in
  its shop's order, nine to a page) and its Talking Parrot's 49 voices, which it has no names for, so they are named as
  MP2 names its own. The songs and sounds are merged into MP3's banks with the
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
- **The hub's two saved games.** With a party and a duel both suspended, the Party Mode hub's cannon asks which to go
  on with and shows each in a panel, the party's with its board's name chosen the same way. All of it is
  `func_8010CC38_modesel`: `mp3-patches/hub_saved_games.c` unpacks the party before the panels are made (making them
  leaves the duel in GwSystem) and puts a guest board's name in the panel, by file select's own functions.
- **Testing.** A frame-dump plan: OR in MP3's unlocks (`0x800CC0DC 0x0000FFFF`, `0x800CC0E0 0xFFFFFFFF`,
  `0x800CC0E4 0xFFFFFF00`), into the room from the hub (w, A, a, A), then wait for omovl 0x69 and press A about 15
  times at 1.2-1.5 s: Toad's welcome, "Free-Play Information", the shelves (glove on the Duel shelf), the shelf's
  books. R there flips; d before the shelf is picked moves to the 4-player one. Quicker and surer: poke MP3's goto
  request for overlay 0x69 with event 1, which opens on the shelves without Toad's talk. `COMBINED_GOTO_TRACE=1` prints MP3's
  every overlay change. A guest's Duel shows its own rules and waits for Start (Enter), at MP2's omovl
  (0x800FA63C) = 0x3F.

## Board select

Decided with Alek: three pages to flip between with the shoulder buttons (and Z, a pad's left trigger, as L), one per game, each with all of that game's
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
would not fit the temp heap). Each time it does, it has the engine unpair that game frame from the one before
(`recomp_hud_cursor_at`), or RT64 slides the old tabs' strips into the new ones' in the frames between, with gaps through
the lit logo. If the lit tab can't be made, the screens show the old window with the game's name.

Each game's pages take its colour: MP1's orange, MP2's green, MP3's blue as MP3 has it. Board select's backdrop is a
model, MP3's file 0x14/4, a 64x64 4-bit texture with 16 colours (its FORM's PAL1). `mp3-patches/boards.c`'s
`func_8000B108_main` hands the file to `combined_menu_colour(game, form)` (0x8F000F68) before the model is made, which
reads its palette; the first call after finds the loader's RGBA16 copy of it in RDRAM by its colours, and each page
turned writes it with the blues and purples (hue 200 to 300, not grey) turned to the game's hue, their saturation
and value kept. A copy is written only while it still holds what was written last, so a screen gone is never written
to. A board picked keeps its game's colour through the setup's steps after it (decision 85); the steps before
board select have MP3's, so B out of it turns it back, and so does the setup's first step (`func_801077E0_msetup`), where
"Reselect the settings?" starts over.

The yellow star behind the board's picture is a model too, whose scale each page sets (`star_sizes` in
`mp3-patches/board_select.c`): MP3's own 2.5 on MP3's pages, 1.23 times that on MP1's and 1.12 times on MP2's, whose
pictures are wider, so that each has the same yellow beside it (#1155). A page turned eases it there over the ten game
frames in which the old picture fades out and the new one in (`star_sleep`, a step in place of each of the loop's
sleeps); the loop reads no buttons until they are over. RT64 draws the sizes between at a display's rate, as it does
any model's.

## Party setup: Party Options

A party has MP1's options (decisions 37 and 78): the Event Block and the Speed and Slow blocks, the Warp, Plus and
Minus blocks (MP1's No Koopa and No Boo are left out), all on by default on an MP1 board and all off on MP2's and
MP3's. An MP1 board has three more. Enable Mario Party 1 items, on by default, is whether the board hands out MP3's
items at all (decision 127; docs/boards.md's "An MP1 board without items"). The other two are off by default: Item Shop, which puts MP3's item shops on it (decision 25;
docs/boards.md's "An MP1 board's item shops"), and Battle Spaces, which makes a few of its spaces MP2's and MP3's
Battle spaces (docs/boards.md's "An MP1 board's battle spaces"); the others have their own. MP1 switches its extras in its
village's item room; here they are part of MP3's setup. They are kept in the
party's `boardData` (`mp3-patches/boards.c`'s `MP1_OPTIONS`, from `src/boards.cpp`'s `mp1_options`) and played as
docs/boards.md's "MP1's party options" says.

Two are the same on every board. Bowser Bomb, on by default (decision 87): off, the party's Item minigames and Bowser
Land's Item Shop hand out no Bomb (docs/boards.md's "The Bowser Bomb off"). Same-Space Duels, off by default (decision
137): a duel starts on any turn where a player lands on another's space, not only in the last five. And MP1's and MP2's
boards have Game Guy Spaces, off by default (137), which makes one or two of their blue spaces MP3's Game Guy spaces.
Both are in docs/boards.md, "A guest board's Game Guy spaces" and "Duels on any turn".

MP3's Mini-Game option (all of them, or its easier set, flag 0x20) holds for the guests' minigames too: `mp3-patches/roulette.c`
marks each of MP1's and MP2's as in the easier set or not.

They are asked on the party's setup, after Bonus, whichever game's board was picked. MP3 asks its rules one
at a time (msetup, overlay 0x78: the number of turns, the Mini-Game option, Bonus, each a step of
`func_80107FB4_msetup`'s table), so `mp3-patches/party_options.c` patches Bonus's step (`func_80107E48_msetup`) to show
the Party Options page after it (decision 116). It has three tabs, changed with L or Z and R: Blocks (the Event, Speed,
Slow, Warp, Plus and Minus blocks), Spaces (Enable Mario Party 1 items, then Item Shop, Battle Spaces, Game Guy Spaces and Same-Space Duels, which say
Experimental until they are well tested, decision 108) and Items (the Bowser Bomb). A new option gets a row of its own in the tab it belongs to
(`options`), and a new kind of them a tab (`tabs`). A on a row turns it on or off, and the line at the bottom says what
the row does. OK, the last row of every tab, and Start go on to MP3's "Are these settings OK?", and B goes back to
Bonus.

Every row is on the page whichever board and ROMs there are, so that the page is always the same: one that can't be
had is grey, can be gone to as the others can, and then the bottom line says why ("Needs Mario Party 1.", "This
board has its own."). A row can also need another one of the page (`needs`): Item Shop is locked while the items are
off, grey with a slash over its switch (`toggle_slash` in `src/logos.cpp`), A on it only makes MP3's sound for no, and
the line says "Turn on Mario Party 1 items to enable", as it does on the items' own row while that is off. The switch
goes on showing what Item Shop was set to, which holds again once the items are on. With neither MP1's ROM nor MP2's all but Same-Space Duels are. What draws the page is shared with the minigame list below (`mp3-patches/setup_box.c`). Duel's setup, whose
steps are others, and Story Mode have none. The bottom line is a lighter blue than MP3's own, which was hard to read on
the box (#870): `texts_make` sets it in that one text window's palette (`func_8005C060_main`), so nothing else's blue
changes.

The rows keep their choice, an MP1 board's apart from MP2's and MP3's and the Bomb's, the Game Guy spaces' and the duels' one for all, over a restart too
(decision 122): `src/party_options.cpp` keeps them in `party_options.txt`, which has only what differs from how they
start out, and `src/boards.cpp`'s `combined_mp1_options` (0x8F000F78) and `mp1_options` read and set them there. An online
match has the host's for every player, sent as the match starts, and writes nobody's file. A test's `COMBINED_MP1_OPTIONS` still applies over it (docs/boards.md's Testing a board).

## Party setup: which minigames a party draws from

The Mini-Game option's star has buttons at its left (`mp3-patches/minigame_toggles.c`, #498). On ALL (Normal Play) there
is one for each game, by its logo: one pressed off leaves that game's minigames out, its button grey, and ALL's picture
turns grey while any game is out. On EASY one button opens a list of every minigame, each ON or OFF, which grows out of
Tumble's caption and shrinks back into it. On ALL, Up and Down go from the star to the buttons and on through them, A
presses one, and Left, Right or B go back to the star, whose A and B are MP3's. On EASY, Up or Down opens the list at
once, with no stop on its button (#931), and closing it is back at the star. B on EASY turns the star back to ALL, one
step back, and only ALL's B goes back to the turns (#1111). Start goes on with the side that shows, from
the star and from a button alike. An arrow above the buttons and one below them say so, MP3's own two turned a quarter, and
all four are a little smaller than MP3's, so they stay clear of the characters below (#533).

The list has a page for each game, its logo at the top, as the #498 mockup has it. A page's first line turns all of its
game's minigames on or off, and each kind (4-Player, 1-vs-3 and so on) starts with a line that does so for the kind. Up
and Down move a row, L or Z goes to the game before's page and R to the next one's, round the three (#687), and B or Start
closes the list. The title has an arrow either side, with the other menus' L and R badges outside them. Above the first line, at the
box's top right, is Apply to Normal Play, On or Off (#533).

A minigame's row has two places, its name and its switch, and the bar behind the name ends short of the switch (#600). A
on the name opens the minigame's description, A on the switch turns the minigame on or off. Right goes from the name to
the switch and Left back, and neither goes further: when they also turned the page, going to the switch and back quickly
ended on another game's (#687). Up and Down stay in the place they are in. The other rows have the switch alone, so A turns
it and Left and Right do nothing.

The description is the Mini-Game Room's window for a book: the picture with "EASY SET", the name and the rules. It opens
over its row, or under it where there is no room above, and goes along with Up and Down. B, or A on the name again,
closes it, and so do a row without a description and another page. A guest's minigame has its picture once one was taken
(`src/room_books.cpp`); until then, and in an online match, its name and rules take the whole window. The list names every
minigame already, so one not yet open in the Mini-Game Room has its rules here too.

After the names of Pedal Power, Cast Aways, Deep Sea Divers, Tug o' War and Paddle Battle is MP1's Control Stick, turning:
they are the ones on the list that have the stick turned (Bowser's Tug o' War is Mini-Game Island's alone).

- **Each choice is its own option's.** A Normal party draws from the games left on. An Easy party draws from the list,
  which starts as the easy set and can have any minigame in it. Left alone, both draw as they did without the buttons.
  With Apply to Normal Play on, a Normal party draws from what is on the list and of a game left on.
  Where the list then leaves out a minigame of a game that is on, a small "Some Mini-Games Off", in two lines on the
  grey ALL star, says why it is grey (#603); a whole game left out shows on its own button instead.
- **Something stays on.** The last game and the list's last minigame can't be turned off. Where a kind has none left (MP1
  has no Battle or Duel ones, or a list has none of a kind), the roulette of that kind still has to land on something, as
  MP3 has no way to go on without a minigame: it draws from all of the kind in the games the party still draws any from,
  and from all three games only where those have none of it. So a list of MP2 minigames alone never brings MP1's or MP3's
  where MP2 has the kind (#533). With few left, one played lately may come again, and one may be on a list twice.
- **Kept and online.** `src/minigame_toggles.cpp` keeps both choices from one party to the next in
  `minigame_choices.txt` beside the launcher's ROMs, and only what differs from the start: a party continued draws by
  what is kept then. Online every player has the host's from the match's start (the `T` lines of the files the host
  sends, as the boards' records are) and player 1's changes come with the match's presses, so all draw alike; nobody's
  own file is written.
- Only a party's roulettes ask it (`minigame_allowed`, `mp3-patches/roulette.c`): not Story Mode, a duel or the Mini-Game
  Room. `COMBINED_ROULETTE`'s entries come up whatever is off.

How it is made: the option's screen is MP3's `func_801138F8_msetup`, which other options share, so
`func_80113E88_msetup` runs a copy of it with the buttons for a party and MP3's own for a duel. The buttons, the ON and
OFF marks, the arrows and the box come from `combined_minigames_picture(kind, dst, look, detail)` (0x8F000FDC, `src/logos.cpp`), the
box in nine pieces cut from the caption's own picture (MP3's file 0x87) so it can be any size;
each step of its growing is a jump to every piece (`recomp_hud_sprite_nudge`), as the renderer's smoothing pulled them apart. ALL and EASY are 16-colour
pictures of one palette, so ALL turns grey by the palette while its side shows. `combined_minigame_choices(choices, put)`
is 0x8F000FD4. MP3's own minigames of each kind are listed in the patch, as its roulette's lists are in the shared board
overlay, which isn't in memory at the setup. The description (`book_open`, `book_fill`) is made as the room makes it
(`mp3-patches/minigame_room.c`): MP3's preview is decoded from its own files, by `D_800A6D44_main`'s second word, a
guest's comes from `combined_room_picture` (one with none has its words across the window and no logo: the page has the
game's above its list already, and no question follows), and MP3's rules are its messages 0x4401 and on, whose order the room's list
(`D_80119200_mgmode`, not in memory here either) changes in a few places (`book_rules`). MP1 has no moving picture of its
stick, only the letter its text draws beside "Rotate" (its file 0/122, 10x12 pixels), so `toggle_stick` takes the knob
from that letter and draws it at eight places around over the rest.

At the top right, the picked board's picture has no star behind it any more (`mp3-patches/board_select.c`): it stuck out
under the picture. The number of turns keeps its own. An MP1 board's picture is twice as wide as MP3's and reached over
the right arrow of the Mini-Game and Bonus steps, so it sits 14 units higher, above the arrow, at the same size.

## The title

The program opens with MP1's title and opening (#1182, `docs/decisions.md` 143), played in MP1. `mp3-patches/title.c` calls
`combined_mp1_title` where MP3's title would come up, after the logos and with MP3's screen black, and goes on to MP3's
file select when it returns. MP3's own movie is never asked for (`__wrap_mp_survey_goto` turns overlay 0x7A's event 2 into 0).

In MP1 the trip is `Kind::Title` (`mp1_goto_hook`): overlay 0x81, the title; left alone it asks for 0x66, the logos before
the opening, and gets 0x61, the opening, instead; the opening's end, its own or a skip's, asks for 0x67 and gets 0x81 with
another picture. Anything else the title asks for is Start, and ends the trip. Three things of MP1's decide how it looks:

- The byte at 0x800ED146, the last party's winner, picks the picture from the table at 0x800C5250: 0 Mario, 1 Luigi, 2 Peach,
  3 Yoshi, 4 Wario, 5 Donkey Kong, 6 or -1 everyone. The trip writes the drawn one there and puts MP1's own value back.
  `COMBINED_TITLE_PICTURE=0` to `6`, a test's, names the first; the ones after it follow in order.
- The wipe's colour (0x800EDEB0). White, which the opening's own end leaves, has the title play its star and logo first; with any
  other it fades in from black.
- The sound set: `omOvlGotoEx` loads the title's for these overlays by itself.

The pictures are 320 x 240. `src/title_pictures.cpp` makes each 864 wide from patches of itself, by the recipes in
`src/title_recipes.inc`: no edge is smeared out and no character or building is there twice. `combined_title_piece` hands it
to `mp1-patches/title.c` as eight sprites side by side, each under the 160 pixels from which the engine takes a sprite for
a picture to stretch. The logo, PRESS START and the copyright are MP1's own sprites, at their places in the 4:3 middle.
