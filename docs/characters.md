# Daisy and Waluigi in the guest games

MP1 and MP2 have six characters, MP3 eight. How the guests pick a character's things in a minigame, and how MP3's
Daisy and Waluigi can come in. `tools/mainfs.py` reads any of the three games' file systems.

## Numbers and places

| | MP1 | MP2 | MP3 |
|---|---|---|---|
| file system (ROM) | 0x31C7E0, 73 dirs | 0x41DD30, 77 dirs | 0x557E20, 104 dirs |
| player's character | 0x800F32B4 + 0x30 a player | 0x800FD2C4 + 0x34 a player | GwPlayer +0x03 |
| character table | 0x800C59A8, 0x14 a row | 0x800CD43C, 0x18 a row | 0x800A178C, 0x18 a row |
| a character's dir | Mario 1, Luigi 2, Yoshi 3, Wario 4, DK 5, Peach 6 | Mario 2, Luigi 3, Yoshi 4, Wario 5, DK 6, Peach 7 | as MP2, Waluigi 8, Daisy 9 |
| in a dir | motions 0-157, models 0x9E (high) 0x9F, faces 0xA0-0xA2 | motions 0-0xD0, models 0xD1 (high) 0xD2 0xD3 and ten more, pictures 0xDE-0xEB | motions 0-0x9F, models 0xA0 (high) 0xA1 0xA2, faces |

All three number the characters Mario 0, Luigi 1, Peach 2, Yoshi 3, Wario 4, DK 5 (MP3: Waluigi 6, Daisy 7). A row of
the table holds the dir (`dir << 16`), the model files and a scale (1.0, 1.0, 1.0, 0.9, 0.8, 0.7). A minigame reads a
motion as `table[chr].dir | n`: a motion's number is its file number, the same in every character's dir, minigames'
own motions too. So a minigame asks for the same file of whichever character plays.

## The formats are one

Models are FORM (HBINMODE: OBJ1, COL1, MAT1, ATR1, VTX1, FAC1, BMP1...) and motions MTNX in all three games, read the
same way (DataRead, Hu3DModelCreate). MP3's Peach model is byte for byte MP2's. The skeleton is the OBJ1's object
count: 0x1D for Mario, Luigi and Wario in all three games and for MP3's Waluigi, 0x23 for Peach in all three and for
MP3's Daisy, whom MP3 itself plays with Peach's motions (her dir has 22 of her own, her win and lose poses among them;
0x800A0748 lists the rest from Peach's). So:

- Daisy plays every guest motion as Peach's own, minigames' included: her model, Peach's dir's motions, made for her
  figure (below). Her win and lose poses are her own (below).
- Waluigi's model has the male skeleton; Luigi's motions should drive it (MP3's Luigi and Waluigi motions match
  track for track where they share one). His proportions are not Luigi's, and his size is in his root: below.
- MP3's motion numbers are not the guests' (MP3 160, MP2 209, MP1 158, few in the same place), so MP3's own Waluigi
  motions fit a guest only by a map made by meaning. His win and lose poses have one (below).

### Their own win and lose poses

MP3 has twelve for each character, its motions 0x2F-0x3A: seven of a win, then five of a loss (files 0x2F-0x3A of
Waluigi's dir 8, 0x07-0x12 of Daisy's dir 9). Each takes the place of the one in the guest's dir that says the same
(`own_poses` in src/combined.cpp), and a win is never given for a loss:

- MP2 has the same twelve in the same order, 0x4E-0x59.
- MP1 has eight, 0x38-0x3F, paired by what they show and how they end. 0x39 (every minigame's win) and 0x3A end as they
  began, as MP3's 0x33 and 0x32 do; 0x38 holds its end and gets 0x2F. The losses 0x3C, 0x3D, 0x3E and 0x3F get 0x37,
  0x39, 0x3A and 0x39. 0x3B, the hop before a party, is neither, and stays Peach's or Luigi's.

Scenes count a pose's frames or wait for its end, so each is retimed to exactly the length of the one it replaces
(`retimed`). They are made for MP3's models, so nothing below about the root or the joints is done to them. The log
says how many went in: `[combined] MP2: Daisy: 12 of 12 win and lose poses their own`, and 7 of 7 in MP1.

### Daisy's figure: her hands outside her skirt

Peach's motions name Daisy's joints right, but Daisy is not built as Peach. Her shoulders (joints 8 and 10 of MP3's
model) rest 14.6 units from the middle, Peach's 18.2, so Peach's arms hung her hands 3.6 units further in. And the
skirt (joint 1) has its size in nearly every motion: Peach's idle has it 1.02 across and 1.12 deep in MP1 (0.98 and 1.10
in MP2), Daisy's own in MP3 0.92 and 0.88. So in a guest's scenes her dress was wider than on the board, where MP3 plays
her own motions, and her hands were in it: in MP1's idle 64% of their vertices, against 14% of Peach's in hers (#802: a
board's opening, Coin Block Bash).

`guest_dirs::fit_figure` puts both right in every one of Peach's motions she plays, her dirs' and MP1's two shared ones:
each upper arm turned out by 6 degrees (tracks 0x4C47), which puts her hands about where Peach's are, and the skirt's
scale times a constant (`Figure` in the guests' tables: 0.92 across in MP1 and 0.945 in MP2, 0.86 deep in both), which
makes her idle's skirt as wide as her own idle's and most of the way to its depth (103 before, 90 now, her own 80). All
the way, at 0.77, her hands were no clearer and her shoes' tips showed under the hem in a board's opening: Peach's idle
stands with its feet further out than hers. Its height stays: the hem is on the ground so. The depth is only for a
motion that stands as the idle does (`stands`: every leg joint within 3 degrees of the idle's, 6 of MP1's and 18 of
MP2's). In the others a shoe kicked back came through a skirt less deep (MP1's 0x43), and MP3's own walk of hers has
Peach's depth too. Worked out over all 357 whole-body motions, her hands went from 0.08 (MP1) and 0.09 (MP2) of their
vertices in the skirt to 0.03, Peach's being 0.03 and 0.04, and her shoes show through it no more than before (0.08 and
0.06). The run still has her hands in it more than Peach's (0.48 of them against 0.33 in MP1, from 0.65). Her own win
and lose poses are made for her and are not touched. The log says `[combined] MP1: Daisy: N motions made for their
figure, 6 of them standing`, and MP2's.

### Waluigi's root: his feet on the ground

MP3's Waluigi model scales its root group (joint 0, the first group in its OBJ1) by 1.201 (0x3F99C0EC), so the whole
skeleton under it is 1.2 times its numbers; his own motions put the root 75.4 up and scale it by 1.201 again. Luigi's
motions, in all three games, put the root at Luigi's height, 68.852 (MP3's Luigi model's root scale is 1), and most have
no scale track. On Waluigi the model's scale stays, so his legs below the root are 1.2 times as long while the root is as
high as Luigi's: worked out joint by joint (rotations Z, Y, X), Luigi's idle put Waluigi's ankles at -5.2, against 9.2
in his own idle and 7.2 in Luigi's, and his shoes were drawn in the floor in every MP1 and MP2 minigame, their toes and
heels showing at his trousers (issue #188). Taking his own bones' positions instead put them lower still (-14.3): his
own idle bends his legs.

So `guest_dirs::scale_root_motions` scales the root's position tracks (kinds 0x1745-0x1747 of joint 0: a Hermite
key's value and both slopes, a linear key's value) of every motion of the guest's dir by its model's root scale
(`root_scale`, read from the high model): Luigi's whole pose 1.2 times as big from the ground, ankles at 8.6. MP1's
motions (stored uncompressed) are scaled in place after `remap_motions`; MP2's (LZSS, kinds 1 and 2) are decoded,
scaled and appended uncompressed, their entries in the copied dir pointed at them, before the dir's slot tables are
made. MP2 numbers a Hermite track 0x23 and any byte (MP1's and MP3's are 0x23CD), and no motion of either dir shares a
value between tracks; a motion that would is left. Daisy's root is 1, as Peach's: hers are left. Stderr's
"Waluigi's root scale 1.201: N motions with their root's position so" says it ran (209 in MP2, 158 in MP1). Bobsled
Run's own motions (dir 0x30, below) are not scaled.

A root scale track (kinds 0x1B45-0x1B47) takes the place of the model's own root scale while it plays. A few of Luigi's
motions have one, for his model: 1 in MP1's 0x06, 0x49, 0x4B and 0x5F and MP2's 0x61-0x63, 0.5 in MP2's 0x82-0x85. On
Waluigi 1 is a sixth smaller than he stands, so `scale_root` scales those tracks too.

Some of Luigi's motions leave part of the pose to the model: a joint with no track stands as the model rests, and MP3's
Waluigi (8 0xA0) rests in a crouch with bent elbows where Luigi (3 0xD1; MP1's 2 0x9E) stands straight. Of the motions
of the whole body, those that turn the root, MP2's 0x59 and 0xCF leave the knees, feet and the root's height, 0x20,
0x25, 0x29, 0x2A, 0x45 and 0xB9 the height, 0x20 and 0x5D an arm; MP1's 0x07, 0x1A, 0x1B, 0x21, 0x36 and 0x37 a hand
and 0x49 the height. `guest_dirs::pose_motions` writes those in from Luigi's model (`posed_motion`) before the root is
scaled, and before MP1's joints are renumbered; stderr: "Waluigi: N motions with the rest of their pose written in" (with
the legs below, 45 in MP2 and 57 in MP1). Motions that leave the root alone (0x13, 0x19, 0x37, 0x6A, 0x97 of every
character) are of the arms and head, played over another, and stay so. Worked out from the files; which minigames play them was not looked up. Seen
in play in Rakin' 'em In, whose own two motions have the same gap (#497).

Most of Luigi's motions of the whole body also place every joint, so Waluigi has Luigi's bones in them, 1.2 times as
long. The others (57 in MP1, 45 in MP2) only turn the joints and place the root. In those his legs were his own, and they
are longer: thigh 32.3 and shin 42.2 against Luigi's 27.5 and 34.1, before the 1.2. The root was as high as Luigi's legs
need, so his shoes were up to 24 under the floor. One is MP1's 0x0F, the pose the bowler of Bowl Over lands in when he
wins, with both shoes in the lane (#816). `pose_motions` writes in the places of the legs' joints (hips, knees, feet: 2
to 7 in MP1's Luigi, 6 to 11 in MP2's) from Luigi's model too (`posed_motion`'s `legs`), so there his legs are as in the
rest. His head and arms stay his own in them. Worked out joint by joint, 0x0F's lowest point goes from 14.2 to 1.7 lower than Luigi's times 1.2. What is
left elsewhere, up to 12, is where Luigi is on his toes or lying: Waluigi's shoes are longer. A test: Bowl Over by the
survey (below) with `COMBINED_CHARACTERS=6217`, the first player the computer's, and look at him after "FINISH". In MP2,
Bumper Balls (0x4D50022E in 0x19's place): his shoes were inside the ball he balances on, and stand on it now.

### MP1's motions outside the characters' dirs

MP1's dir 0x0A holds two motions of the whole body for each character, six files in the order Mario, Luigi, Peach,
Yoshi, Wario, DK: 0x8B-0x90 the jump at the dice block (the board's opening, overlay 0x62; also named by the bonus Stars'
0x42 and 0x43, Bowser's Magma Mountain's 0x59 and 0x5A, Eternal Star's Star 0x5E and the minigame stadium's screens), and
0x91-0x96 a pose as a Star is bought (0x44). The scenes pick the file by the player's character, so a guest played the
stand-in's on MP1's joint numbers: Waluigi hit the dice with one leg stretched to the ground and his head thrown back
(#617), and Daisy's was wrong the same way. `append_shared_motions` makes theirs as their dirs' are made (Luigi's and
Peach's, joints renumbered, Waluigi's root scaled: Luigi's jump has a root scale track of 1), and
`dress_shared_motions` names them in the stand-in's place while a trip lasts. MP2's dir 0x0A has such files too
(0x86-0x91), but nothing in MP2 names them: its opening's jump is in the characters' own dirs.

## What breaks at character 6 or 7

Everything indexed by character has six rows; a seventh reads the next table or code:

- MP1: the character table, 0x800C4350 (board models), the voice groups of 7 (0x800B89A4, overlays' `base + chr`),
  names `44 + chr` in the message bank (ROM 0xFCB860), UI tables 0x800C42C0, 0x800C431C, 0x800C537C, 0x800C4334,
  and some minigames' own tables (Face Lift 0x800FC77C, Ground Pound 0x800FA084, Handcar Havoc 0x800FF3A0).
- MP2: the character table, 0x800C9A70 (faces and their animations, 0x28 a row), and the minigames below.

So a Daisy or Waluigi player keeps the slot of a guest character no other player has (src/combined.cpp does this
today), and what is read for that slot is made Daisy's or Waluigi's: the slot's dir's models are MP3's, its motions
Peach's or Luigi's, its scale 1.0, its faces, voice and name theirs.

## Character Models: High Detail in the guests

Settings > General > Character Models (`character_detail`, High Detail the default) is one option for all three games.
MP2 and MP1 come linked in with their own swaps (lib/mario-party-2-recomp's and lib/mario-party-recomp's
src/game/character_models.cpp), and each asks lib/mario-party-engine's `mp_character_models::high()`, which reads
MP3's general config, the one Trinity writes. With High Detail:

- MP3's scenes and boards, the guest boards included (they run on MP3's board code): each character's high model,
  0xA0 (Daisy 0), a board's player pieces too, by MP3's swap.
- MP2's minigames: DataRead of a character's low or medium model (0xD3, 0xD2) reads the high one, 0xD1, and of a
  costume's low model (0xD4-0xDC, even) the high one after it, and the low face motion 0xDE the high's 0xDF; a face's
  texture name `c00Xn_0_DEF` becomes `c00Xl_0_DEF`. The swap finds a character by the table row's dir, and a guest's
  dir of the slot has the same entries pointing at MP3's files (above, MP2's models), so a Daisy or Waluigi stand-in
  reads MP3's high model as MP2's own characters read theirs, with the faces named as the slot's (The faces, by name).
- MP1's minigames and board scenes: the light model 0x9F reads the high one, 0x9E, and the face is set up as the high
  model's; a guest's 0x9E is MP3's high model, its head and body named as the slot's in both (A head on something
  else, A bag on the body). Grab Bag's two scenes keep the light model, for MP1's own characters and the guests: it
  crashes with high ones.

Daisy and Waluigi take their high model wherever a game's own characters do, as their high and low models share a
skeleton (Peach's, 0x23 objects, and Luigi's, 0x1D). Where a minigame draws a character from a file of its own, not
the character's dir, the swap doesn't reach it, for MP2's own characters or the guests, and theirs stay what they were:

- Sneak 'n' Snore's player models (0x42 0x06-0x0B): light models made for the minigame. The guests' are MP3's low
  models (below, MP2 minigames with their own character files), as the stand-in's model has another skeleton.
- Speed Hockey's cars, Shell Shocked's tanks, Bowl Over's pins, and Bobsled Run's and Sky Pilots' riders (the guests'
  made from MP3's low model): models of their own, as the minigame has them.

Changing the option takes effect from the next scene. Testing: a frame dump with `COMBINED_CHARACTERS=6753` and the
survey's event `0x4D50GGII` (GG 02 for MP2, 01 for MP1, II the minigame) in a 4-player minigame's place (MP3's 0x19),
its groups `0x00010203`; once with `character_detail` "Original" and once "High", a frame each while the minigame
plays. The plan reads the RAM of the game that runs, so wait on the guest's own omovl: MP2's 0x800FA63C is the
minigame's id less 5 (0x25 is 0x08), MP1's 0x800F09F4 the id itself.

## MP2's models, motions and faces

MP2 reads everything of a character's (models, motions, face pictures: the table at 0x800C9A70 holds file numbers
0xDF-0xE8, put with the character's dir) as `dir << 16 | file`, and DataRead finds a dir by DataDirTbl (its pointer
at 0x800D81C8), each dir's offset from the file system's start. So src/combined.cpp (guest_dirs) gives Daisy and
Waluigi a dir each, appended to MP2's ROM as it is loaded: a copy of Peach's dir 7 (Daisy) or Luigi's dir 3 (Waluigi),
all 236 entries, so every motion is MP2's own, with these entries pointed at MP3's files, taken as they are from MP3's
ROM but for the number of their compression. The kinds are the same, numbered otherwise: MP3's DecodeData has fslide
as 3 and 4 and RLE as 5, MP2's (its jump table at 0x800D1EB0) fslide as 3 and RLE as 4, and MP2 uses no 4 of its own.
Most of MP3's models are 4, which MP2 would decode as RLE, writing garbage past the end of the model's buffer into the
heap (a crash in the synthesizer's player list, `__nextSampleTime`, a frame into the minigame), so they go in as 3:

| MP2's entry | Daisy (MP3 dir 9) | Waluigi (MP3 dir 8) |
|---|---|---|
| 0xD1 high, 0xD2 medium, 0xD3 low | 0, 1, 3 | 0xA0, 0xA1, 0xA2 |
| 0xD4-0xDD (low, high in turn, the same skeleton) | 3, 0 | 0xA2, 0xA0 |
| pictures 0xDE-0xEB | 0x1A-0x27, in MP2's order | 0xA3-0xAB: MP3 has nine where MP2 has fourteen |

Waluigi's nine match MP2's Luigi's 0xDE-0xE2, 0xE6 and 0xE9-0xEB byte for byte (0xE9 and 0xEA one picture); 0xE3-0xE4
are 0xA7's, 0xE5 0xA8's and 0xE7-0xE8 0xA9's (the one of MP3's nine no MP2 picture matches). While a minigame
plays, the stand-in's DataDirTbl entry is that dir and its row's scale (+0x10) is 1.0, MP3's for both; DataDirInit's
kept file table (DataFileRomAddr, 0x800D81CC, and its offsets) is made the new dir's if it holds the old one's, as
DataInfoRead reads a cached file by that table alone. While MP2 has opened no dir since its boot (parked from it, the
first MP2 minigame of a run), the kept table is DataInit's: DataDirTbl itself, so the ROM's offsets are never copied
over it then (stand_in_rom), or the stand-ins would play as themselves. All of it is put back as the minigame ends.

## MP2's names in a minigame

A minigame writes a player's name in text ("LUIGI WON!", "MARIO / LUIGI WON!") from a table in MP2's main data,
0x800CD028: a pointer a character, Mario to DK, to the name in 7 letters centred in spaces (" MARIO ", "  DK   ", ROM
0xD3EDC-0xD3F0C, beside "  ALL  ", "WON", "LOSES"), drawn in the minigames' own letters, every one of which Waluigi's
and Daisy's names use. src/combined.cpp writes "WALUIGI" or " DAISY " over the name of the slot one plays as the
minigame starts, and MP2's own back as it ends.

A banner that names two players ("MARIO  LUIGI  WON!", func_8006F10C, a message of type 0x11) draws them side by side,
centred at x 85 and 220 (236 after DK), 22 units a letter and 11 a space, so MP2's own names, 5 letters each, are 25
units apart. WALUIGI's 7 letters reach 22 units further to each side: by a centred name it left 3, and the two read as
one (DAISYWALUIGI, #222; WALUIGIYOSHI, #428). So the shorter of two such names is moved 22 units outward, which keeps
MP2's 25 (`mp2-patches/names.c`). Three players' banner (type 0x15, func_8006FCE4) and four's (0x16, func_800708AC) fly
their names in at half size, and only where they come to rest counts: in three's the first two change sides, the first
from x 95 to about 230 and the second from 210 to about 85, with the third alone above them; four's go from x 50 and 260
to 80 and 230, in two rows. The same 22 units outward keep MP2's space there too, 35 to 40 units.

The order is the message's own, not the players': most 2 vs 2 minigames name the lower player first, but five (0x1A,
0x1F, 0x20, 0x42 and Torpedo Targets, 0x43) seat each team's two at random in the rules screen (func at 0x80108170) and
name them by seat. #222's fix went by the lower player and put half of Torpedo Targets' names on the wrong side. So the
names are placed as the message is made (func_800691FC, which every one goes through), before its letters are: a moved
name is a copy with 4 spaces before or after it, the table's pointer made its, and every next message points the table at
MP2's own again, so a name alone is on its centre.

MP2's Face Lift (minigame 0x0C, its overlay at ROM 0x1CFB60, 0x80102800) draws each player's name in their corner from
a table of its own, as MP1's does (Face Lift, below): pointers by character at 0x80109A24 (ROM 0x1D6D84) to full-width
Shift-JIS strings (ROM 0x1D6E70, DK's 8 bytes, then 12 each, 68 in all). It has no strings it doesn't read to write
over, and right after them comes its "ＡＢＣ", which it draws, so `face_lift_names` fills the 68 bytes anew while it plays:
each name the six slots need once, one after another (64 bytes with both guests), and all six pointers made theirs.
MP2 reads a name a byte at a time (func_8008D4DC, func_8008D3C8), so one may start at an odd address. Until then the
corners said the slots' (#360). Stderr's "Face Lift (names): MP2's MARIO's is DAISY" says it ran.

The message bank's names (ROM 0x1142DD0, messages 0x46 + character and 0x4C + character, read by func_80068CD4_698D4)
are not read in a minigame: there the bank gives the explanation its minigame's name (0x3D9 + its number) and its
pages. The explanation does name players: where the two sides of a 1 vs 3 or 2 vs 2 have controls of their own (Bowl
Over, Torpedo Targets), each side's Controls page is headed by its players' names (func_80103C84 of overlay 0x5F, and
0x60's), message 0x1BA + character, which is the name picture of the next paragraph. The results after a minigame are
MP3's.

MP2's text, in the scenes of its boards (docs/boards.md: the opening's turn order, the Bowser space, Chance Time,
Last 5 Turns and the party's end) and in a minigame's explanation and pause box, where the players' names head their
side's controls (Torpedo Targets', a 2 vs 2, #427, #468), names a player by a picture, not a message: control code 0x18 and a character's number ("goes to \x18\x03!" in the Bonus Stars' awards,
"Captain \x18\x03!!!" in the Superstar's story) draws that character's name in green capitals. func_8008AA90 draws it
as a sprite from a file of dir 0 (Mario 0x46, Luigi 0x47, Peach 0x48, Yoshi 0x49, Wario 0x4B, DK 0x4A: a 38x12 4-bit
picture of the name's letters from column 0), named by a 12-byte row of a table in MP2's main data at 0x800CD988 (the
file at +4, the room the text gives the name at +9). MP2 has no picture of WALUIGI or DAISY, so src/combined.cpp
(window_name_for) puts them together from the letters of MP2's own names as it loads the ROM, a column apart (WALUIGI
needs 40 columns, so its picture is widened). They go in the ROM's free end, and while MP2 plays a scene or a minigame
the stand-in's dir 0 entry points at its player's picture and its row's room is made the picture's, MP2's own again
after (stand_in_rom). Until v0.2.3 that was in the board's scenes alone, so a pause box said the slots' names: with
it in every minigame, Move to the Music had crashed as it started, at an allocation in func_80025384, on a broken
heap. That was the faces' fault (The faces, by name, below), fixed a day later, not the names'.

Some minigames draw a name as a picture instead: Slot Car Derby's corners (MARIO over its speed), Deep Sea Salvage's
(over the coins), Rakin' 'em In's, Quicksand Cache's and Torpedo Targets'. The pictures are files of MP2's data file
system (`tools/mainfs.py`), dir 0, files 0x28 + character, Mario to DK: 60x12, 8-bit colour, orange to yellow letters
outlined in purple, each letter centred in a 12-pixel cell (DK's two are not). Each of those minigames, and MP2's main
code, reads them by a table of its own of the six file IDs, so the file entries are the one place to change.
src/combined.cpp makes WALUIGI (84 pixels wide) and DAISY from MP2's own letters as it loads MP2's ROM: W from WARIO,
A from MARIO, L, U, I and G from LUIGI, Y and S from YOSHI, D from DK. It puts them in the ROM's unused end (0xFF from
0x1E2AFA0) as files of dir 0. As a minigame starts, it points dir 0's entry for the slot a stand-in plays at the
stand-in's picture. It points the copy of dir 0's entries DataRead keeps in RAM at it too (0x800D81CC: the ROM address
of the dir it holds; 0x800D81D4: the copy), when that copy is dir 0's. As the minigame ends, it puts both back.

MP2's Chance Time (its overlay 0x34, an MP2 board's) has names of its own in its overlay's data, ROM
0x2672E0 (DK, 4 bytes) to 0x267304 (MARIO, 8 bytes each; VRAM 0x801101E0, pointed at by a table at 0x801100C8). It
copies them with sprintf into the arguments of the messages whose blocks name players (0x801107C8, 0x80110818,
0x80110828), not into its other lines (Bowser's "not enough Coins" names nobody). The overlay is read from the ROM
after the handover, so the same writes give the slot a stand-in plays the stand-in's name there ("WALUIGI" just fits
in 8 bytes): with Waluigi and Daisy in Mario's, Luigi's, Peach's and Yoshi's slots, the table in RDRAM during the scene
reads DK, WARIO, DAISY, WALUIGI, DAISY, WALUIGI. A stand-in never
plays DK's slot, whose 4 bytes are too short: it takes the first of the six nobody has, and four players leave one of
the first five free.

Its blocks show each player's character as a flat icon: dir 0x44 file 2, one picture of seven 32x32 frames at 8 bits a
pixel in one palette (Mario's to DK's, by the player's character, then Bowser's). MP3's blocks show its round faces,
nothing of this kind, so every added character's (Waluigi, Daisy and Party Extras' looks) is made from the head of their
own MP3 model as the program starts (`src/flat_icons.cpp`, #869; on MP1's blocks two are drawn, below): the head is drawn turned to the side the originals
look to, each of its pixels is put down as the character's colour, bare (the block's own colour shows, as in MP2's
faces) or line by the rules in `LOOKS`, patches too small to read go to what is round them, and the shape is filled flat
and outlined in the originals' own dark. No picture of an icon is in the program. (Until v0.2.6 Waluigi's and Daisy's
were Luigi's and Peach's in other colours, #479, then drawn by hand, and the looks' were their shaded portraits.)
src/combined.cpp (`chance_icons`) adds their colours to the palette, those used most first and the nearest there is once
it is full: 192 colours become 207. The file goes after MP2's ROM uncompressed. As the scene starts, the stand-in's frame in it becomes its guest's
and dir 0x44's entry points at it; both are put back as it ends. Its status boxes are MP3's, with MP3's faces
(`mp2-patches/panels.c`, docs/boards.md).

## MP2's voices

MP2 plays a character's voice line as one sound of a run of six in its sound bank, Mario's plus the character
(func_80079718 and func_800797DC: `base + chr`). MP3 has a run of nine for each of its lines, the first a silence
(CharFXPlay: `base + chr + 1`), so Waluigi's is the line's 8th sound and Daisy's its 9th. Each game's sound effects
are one Hudson SBF0 bank (MP2's boards' and minigames' at ROM 0x190A090, its title's and menus' at 0x1CBF410; MP3's at
0x1A56870); voices are among the effects, not in a bank of their own. MP2's minigames use ten lines, and
a row of sounds of the player's body:

| MP2 (Mario's sound) | MP3's nearest (its first sound) |
|---|---|
| 0x0F5 | 0x262 |
| 0x0FC, 0x2CA | 0x26B |
| 0x103, 0x1B8, 0x4B6 | 0x2BD |
| 0x10A | 0x27D |
| 0x111, 0x1DF, 0x2C3 | 0x286 |
| 0x034 (walk's footstep) | 0x01F |
| 0x03B (run's footstep) | 0x028 |
| 0x049 (landing) | 0x043 |
| 0x042 (jump) | 0x03A |
| 0x050 | 0x031 |
| 0x057 | 0x04C |
| 0x05E | 0x055 |
| 0x065 | 0x05E |
| 0x06C (hip drop's landing) | 0x067 |

"Nearest" is by ear and length: MP3 recorded its lines again, so none is MP2's. The nine from 0x034 on are no voices but
the sounds of a player's body. Each player has a row of them, the same places in the same order in all three games (MP2
0x800BF7E4, MP3 0x800EB784, MP1 0x800B89A4), so MP3's own of each place is the stand-in's.

The body's sounds are a few samples, told apart by their scripts: 0xB5 sets a sample rate (11025 or 8000) that stands
above the wave's own (22050), and the note a pitch of the character's, in cents. Played at the wave's rate and no pitch a
stand-in's steps came out 8 to 12 semitones too high, and without a line for the jump and the landing they had the slot's
character's: Waluigi in Mario's slot jumped with Mario's high one (#387).

Move to the Music's dance cries are no line's run: each character has four of its own, sounds 0x195-0x1A8 (Mario's
four, "Woohoo!", "Hee hee!", "Yee-hee!" and "Oh!", then Luigi's, Peach's, Yoshi's and Wario's; DK's after them, never a
stand-in's), recorded for this minigame alone. A step plays one from a table of the minigame's (0x8010CC0C, seven
moves of 4 bytes a row, the sound at +2), its row read by the dancer's character, so a stand-in danced with its slot's
character's cries: Daisy in Mario's slot said "Woohoo!". A stand-in's four are each MP3's 0x2BD in its own voice,
Daisy's "Yahoo!" and Waluigi's laugh: MP3's other lines are sentences ("Yeah, Daisy's the superstar!") or cries of
alarm, not a dancer's cheer.

A bank's header (its 0x40 on) gives the offset and size of each table, and MP2's loader (func_80014520) reads them
into its audio heap (0x802E0000, 512 KiB, a bank using about a third) by those, so the bank can grow:

- waves: 16 bytes each, {envelope, sample rate, wave table, pan and volume}, then what they point at, as offsets from
  the table: an envelope (0x10), an ADPCM book (order, predictors, then order × predictors × 16 bytes), a loop
  (0x30) and a wave table (0x18: the samples, from the bank's samples' start, their length, type, loop and book).
- sounds: an offset each from the table, then each sound's layers (a byte of their count, its priority, 6 bytes, then
  8 a layer: flags and its script's offset), then the scripts: 0x93 the wave, 0xB5 its sample rate, 0x94 the volume,
  0x9B, 0x90 the note with its pitch in cents (16 bits, signed), 0x91 the note's end, 0x80 the script's. An op with its
  bit 7 clear is the same op with a delay in ticks after it: `10 <ticks> <pitch> 91` is a note held that long. 0x81
  does nothing (a wait, with a delay), 0x95 steps the volume, 0x82 goes back a number of times (a count, then a 16-bit
  offset) and 0x83 jumps (a 32-bit offset), each from its own place. A tick is a 60th of a second.

src/combined.cpp (guest_voices) grows MP2's bank as its ROM is loaded: the waves table again after the ROM's end, with
MP3's waves added as new ones, one for each line's sound of Waluigi and Daisy (their samples after the ROM too), and the sounds table with a sound for each
line's or cry's Waluigi and Daisy that plays it at MP3's rate and pitch, and at MP3's volume but where that is too
quiet for MP2, after MP2's own sounds (none of MP2's numbers moves). MP2 loads the bank
anew each time it leaves its title and menus (func_80079DB4), so the sounds a stand-in's lines play (a line's sound of
its slot, and its slot's character's cries) are pointed at those while one plays, at each of MP2's frames, and put back as the minigame ends.

A script says how a sound ends, too, and its wave may be much longer: Daisy's cry (0x28E) is 2.04 s of samples, which
its script plays at full volume for 20 ticks, fades 4 steps every 2 ticks to nothing and ends after 82, 1.4 s. So
each of the sounds has MP3's ending after its note, to the script's end (`read_ending`, a jump followed): played to
the samples' end, Daisy's cry ran on well after MP3's was over (#674). MP2's own cries (0x111) end the same way.

MP2 plays its lines louder than MP3 its own. A script's volume counts as its square, so a line's loudness is its wave's
(its loudest 0.3 s) + 40 log10(volume / 127) dB: the winner's cheer (0x103) is -10.9 dB on average over MP2's six
characters and -13.9 dB over the same six in MP3, where Waluigi's laugh is the quietest, -16.2 dB. At MP3's volume it
was lost in the winner's music (issue 387, "does not play"). So a line more than 1 dB under MP2's six has a volume of
its own (`Line`, and `CRY_WALUIGI` and `CRY_DAISY` for the cries) that brings it to their mean, or to the full 127.
MP1's lines play at MP1's own volumes (mp1_voices), and need none.

### Party Extras' characters

Toad, Baby Bowser and Belltop play in the slot of an MP3 character nobody picked (Mario's, Luigi's, Waluigi's or
Wario's), and said that one's lines in all three games (#635). MP3 has clips of them for other things: Toad's four
calls (0x298 to 0x29B), one of Baby Bowser's (0x2A0) and none of Belltop, the bell that starts the duels,
who says Game Guy's laugh (0x2A1). Its `mp3_extra::voice`
(src/extra_characters.cpp) says which stands for each of MP3's ten lines, and at what
pitch: with one clip, a loss is it lower and a hurt it higher. MP3 asks it as each sound effect starts, so MP3's
boards, minigames and results have theirs with nothing here.

MP2's and MP1's minigames and scenes: guest_voices and mp1_voices take those clips from MP3 beside Waluigi's and
Daisy's (`says`: who, and MP3's line, to MP3's sound and its pitch), and `dress` points a player's lines at its extra
character's, in its own slot as in a stand-in's. The sounds of its body stay those of who it plays as. MP2's bank has
the same recordings of Toad and Baby Bowser (0x11E to 0x121, 0x145), but not that laugh.

MP1's and MP2's boards: their events play a player's voice from MP2's or MP1's sounds (mp3-patches/boards.c,
`guest_voice` and `mp1_cry`), which MP3 doesn't ask about, so an extra character has MP3's line there, as Waluigi and
Daisy do.

In MP2's and MP1's minigames and scenes they look like themselves too (#634); on guest boards MP3 draws them as on its
own. `src/extra_guests.cpp` makes what the two games need from MP3's ROM as the ROMs load, in about 0.2 s a game:

- A body: MP3's own model of theirs, its head's and body's meshes and its face's texture renamed to what MP2 or MP1
  looks a part up by, and its textures' names marked with the look, as a game keeps one texture of each name and Baby
  Bowser's three colours share theirs. Toad's three looks share a body, as Baby Bowser's three do: `BODIES`. The names
  of a look MP3 dyes (the blue and the yellow Toad, every Baby Bowser) have another first letter there.
  A model has a movement of its own, to stand in where a scene asks for none (MP2's ending); Belltop's has none in MP3,
  so his is Mario's, made over.
- Movements: MP3 has only its own for them, so each of Mario's in MP2 and in MP1 is made over for the body
  (`mp3_extra`'s retarget, src/retarget.cpp), the way MP3's Party Extras makes MP3's. A
  game goes from one movement to the next by the angles, so each is made to end on the ones nearest those the body
  stands at: a movement that ended a full turn from them swung the arms once round on the way back (#835).
  One that leaves the body alone (five of Mario's in each game) is laid over another by the game, as Bash 'n' Cash's arms
  holding the hammer are over the run, so it moves the same parts of theirs and no more: with the rest of the body in it
  too, their legs stood still as they ran (#1072).
- A dir for each look in each slot it can have (`extra_dirs`, `mp1_guest_dirs::extra_dirs`), as Waluigi's and Daisy's.
  Where MP1 gives a movement a length by the slot (above all Chance Time, below), theirs is retimed to it first.
- The pictures: heads, status boxes, Chance Time's icons and the signs with a player's face are MP3's of them, in each game's sizes
  and colours. Names are TOAD, BABY B and BELLTOP where a game has room for so many letters, drawn or written.

An extra that plays as Mario, Luigi or Wario sits in that one's own slot, and one that plays as Waluigi in a stand-in's:
that slot is first dressed as Waluigi, then as the extra, and undressed the other way round. So whatever has no file of
the extra's is that of the one it plays as.

Files the minigames keep for each character are the extra's own where they show the character or move their model
(`extra_files` for MP2, `append_extra_files` for MP1): the small heads, Look Away's heads and faces, Sneak 'n' Snore's
players, Day at the Races' bubbles, Bobsled Run's push and jump, Dizzy Dancing's stagger, Rakin' 'em In's levers and
Mecha-Marathon's winding up; in MP1 also Mario Bandstand's faces and Shy Guy Says' flags, hung on the extra's own hands.

What is only in a character's colours or shape is the extra's own too, by one recipe each (`extra_pieces`, in
`src/combined.cpp`), so all seven looks are told apart in every minigame as on a board:

- Riders, drivers and dolls are MP3's model of theirs, posed as Mario's file has him (`piece` and `doll` in
  `src/extra_guests.cpp`): Bobsled Run's seated riders in both games, Sky Pilots' pilots, Speed Hockey's drivers with
  the three movements Mario has there, and the Crane Games' dolls. `PILOT_LIFT` and `RIDER_LIFT` move a body that
  would sit too low or too far back, and `PILOT_HEAD` makes a pilot's head smaller.
- Cars, tanks, shells, submarines, pins, balloons, penguins, magnets, archers, targets, barrels, gloves and Sky Pilots'
  passengers are Luigi's file in the look's colours. A car's or a pin's head is found by name and is the player's own
  model's; under Torpedo Targets' glass it is about two thirds of its size (`SUB`, `OTHER_SUB`), as it would come out of it.
  MP1's pins and MP2's shells are made from each slot's own file, where the minigame looks its parts up by the slot's
  names. MP2's Bowl Over pin is Luigi's in every slot, so its table takes Luigi's dummy's name there (below; #757).
- The colours (`SHADES`): Toad white with blue or with yellow, Battle T turquoise with orange, the Baby Bowsers their
  shell's purple, red or blue with orange, Belltop yellow with crimson. A thing of one colour is white for both the blue
  and the yellow Toad: they have one square on the character select, so only one of them is in a party. MP3's own
  minigames have the same colours from `src/extra_characters.cpp` (`COLOURS`, `THINGS`), Belltop's crimson
  first, as Daisy's things are yellow there (#953): a colour changed here is changed there too. The balls of Bumper Balls
  and the boards of Skateboard Scamper take the first two of them as well (`slot_pictures`, below). Sneak 'n' Snore's
  barrels have a stencil of each body (`STENCILS`: a mushroom, a horned head, a hat with a 7), as MP2's have its
  characters' marks.

MP1 and MP2 keep one texture of each name, so what is painted is renamed with the look's number.

In Sneak 'n' Snore a player ducks into a barrel made for Mario's body, with the barrel hung on one of its joints. An
extra's body is another shape, so its movements there are made over once more (`in_barrel` in `src/extra_guests.cpp`):
the barrel's hook goes to the middle of the body, the arms are small and still, and a head that is wider or taller
than the barrel shrinks towards its chin as the body goes down, so none of it shows when the lid is shut. A high head
sits a little deeper, and so does a pointed chin, so Belltop's stays behind the rim.
Baby Bowser's head is most of him, so over the barrel it is 0.58 of its size (`HEAD_IN_BARREL`), a little less than Mario's
beside it (#885). Wherever else his head is on what isn't his body it is 0.7 of its size (`BABY_BOWSERS_HEAD`): on Shell
Shocked's tanks, Filet Relay's penguins, Bowl Over's pins, Deep Sea Salvage's subs, the cars and sleds, and alone in Look
Away. Torpedo Targets' subs have their own, by the glass. In Sky Pilots the camera is behind the plane with the passenger's
head right before the pilot, so there a Toad's cap and Belltop's are smaller too, passenger (`PASSENGER`) and pilot
(`PILOT_HEAD`) alike: twice as wide as the others' heads, they hid the pilot (#906).
His head in MP3's file is open at the back, where his neck goes into his shell, and showed the inside of his mouth there
wherever it is without his body, as from behind in Bobsled Run (#906). `with_closed_neck` puts a lid of his own skin on
that opening. Where the minigame itself joins the head to a part of the thing
(pins, Deep Sea Salvage) that part is made smaller in the file (`resize_part`), which the head takes its
size from. The Slot Car race writes the head's size, and DK's move, from its own table by the slot's
character, so there his slot's entry in the ROM's table is changed while it plays (`slot_car_heads`), and MP1's rules, which
show the cars too, do the same (`mp1-patches/slot_car.c`).
A Bowl Over pin has a skeleton, and there the size is the bone's of that name (SKL1), the mesh's own not used. Look Away
writes the head's own size as it turns, so there it is the model's root that is smaller.

A test: `COMBINED_EXTRAS`, a look a player (0 blue Toad, 1 Battle T, 2 to 4 Baby Bowser purple, red and blue, 5 Belltop,
6 yellow Toad, `-` none), with `COMBINED_CHARACTERS` saying whom each plays as (0, 1, 6 or 4, as a party gives them), and
the survey's event for the minigame. Look at each in Mario's or Wario's slot as well as in Luigi's: what is made from
Luigi's file is right in his. `COMBINED_CHARACTERS=4170,COMBINED_EXTRAS=-5-2` has Belltop as Luigi and Baby Bowser as
Mario. The menus, the board and MP3's own minigames take no look from it: there New Characters has to be on
(`party_extras` "On" in `general.json`) and the characters picked by hand.

## MP1's models, motions and faces

MP1 reads a character's files as MP2 does, `dir << 16 | file` from its character table (0x800C59A8, the dir at +4,
the high and low model's numbers at +8 and +0xC, the scale at +0x10). Its DataDirTbl pointer is at 0x800D12F8, and
the kept file table at 0x800D12FC (its dir's ROM address) and 0x800D1304 (its offsets). A character's dir has 163
files, numbered the same in each: motions 0-0x9D, the high model 0x9E, the low 0x9F, and faces 0xA0-0xA2. So
src/combined.cpp (mp1_guest_dirs) gives Daisy and Waluigi a dir each, appended to MP1's ROM as it is loaded: a copy of
Peach's dir 6 (Daisy) or Luigi's dir 2 (Waluigi), every motion MP1's own, with its two models MP3's:

| MP1's entry | Daisy (MP3 dir 9) | Waluigi (MP3 dir 8) |
|---|---|---|
| 0x9E high, 0x9F low | 0, 3 | 0xA0, 0xA2 |

MP1's DecodeFile knows two compressions, none (0) and LZSS (1), and leaves a buffer as it was for any other. Most of
MP3's models are its slide (4), so they are decoded as MP1's ROM is loaded and stored as none.

MP1 colours a face by its material only in part: func_8002E488 gives the material's diffuse colour to one directional
light and, where the scene sets D_800ECB14's 0x200, its ambient to the ambient light, and the scene's other lights
shine their own colour. MP1's characters' materials are grey, their colour all in their textures, so that never
shows on them. MP3's Daisy has parts with no texture, coloured by their material alone: her hair (COL1 ambient
5C2600, diffuse BB4800) and two of her skin's (7E6156/FDC2AC, 7F5741/FEAE82). In MP1's dim minigames (Hot Rope Jump,
Piranha's Pursuit, Pedal Power, Teetering Towers) those came out pale, the hair near white (issue #107). So as MP3's
models are taken, mp1_guest_dirs (`textured_colours`) gives each part whose material's ambient is not grey (a grey
darker than 7F7F7F, or black, is a colour here: Peach's space suit has 000000) a texture
of one colour, its material's diffuse (16x16, 4 bits, a BMP1 and a PAL1 named in STRG as the model's first texture's
with `_m<material>` and `_p<material>`: MP1 keeps textures by name, func_80037DA0), an ATR1 entry for it, and the
model's grey material (7F7F7F ambient, FFFFFF diffuse), which it makes for a model without one. MP1 then lights it as it lights its own characters' textures:
ambient D/2 and diffuse D, which is how MP3 draws her materials (each D/2, D). Waluigi's own untextured parts have
light grey ambients and are left, but in an MP2 costume he has Luigi's coloured arms and legs, and no such grey
material: until issue #1054 those stayed pale.

The faces 0xA0-0xA2 are pictures the model maker puts on a model by a texture's name ("luigi_lod_DEF",
"pe_lod1a_DEF"), on a path (0x80008DE0) only overlay 0x70 turns on (0x8000960C sets 0x800B895A), which is not a
minigame. So the copy keeps Peach's or Luigi's there, and no minigame reads them. While a minigame plays, the
stand-in's DataDirTbl entry is that dir, its row's scale 1.0, and the kept file table the new dir's if it held the
old one's, as in MP2. All of it is put back as the minigame ends, and as one of MP1's board scenes ends: a scene's
left in place (up to v0.1.20) dressed the slot on into later trips, where another party's player whose own character
it is played as the stand-in (a party on an MP1 board with the setup's Mario, Luigi, Peach and Daisy, then Yoshi in
the next: Grab Bag's two Daisies, issue #80).

The status boxes of MP1's board scenes (Chance Time, the Bowser space, Boo, Koopa; main's func_80053D88) draw a
player's face from a table of six file numbers by character (0x800C5680, `0x0A << 16 | 0x37` Mario to 0x3C DK): 30x30
pictures at 8 bits a pixel in dir 0x0A, LZSS, over the box's frame 0xA001F. The stand-in's character is the one the
scene reads, so its face showed: Yoshi's for Daisy. mp1_guest_dirs (`append_faces`) makes one for each from MP3's
status box of theirs (dir 0x13, 0x10D and 0x10E): the 30x30 square inside its frame (the colours that are not those
of its top and bottom four rows), in Mario's face's header, clear where his is clear and black where his is drawn and
MP3's square has its rim: the greys joined to the box's edge, bevel and all, since the frame's white is also that of
their eyes, teeth and Waluigi's hat, which went black with it (issue #495). Dir 0x0A is written again after MP1's ROM with the two as files of its own (none
compressed), the file system pointing at it, and while a scene plays the stand-in's entry of the table names theirs
(`dress`, put back by `undress`).

Peach's Birthday Cake's robbing (overlay 0x4C, a rival on a planted pot) stands the pot owner's sign by the pot:
`MBModelCreate(0x1D + their character)`, a row of MP1's board models' table (0x800C4350, 16 bytes a row: data
number, its shadow's, scale, shadow's). Rows 0x1D-0x22 name dir 0x0A's 0x9F-0xA4, Mario's to DK's: a model of one
32x64 texture of 16 bits a pixel whose top is the character's status box face (the 30x30 picture above) at (1, 1) on
a black square. So the stand-in's sign showed: Luigi's face on Waluigi's pot. `append_faces` makes each a sign too,
Mario's with their face drawn over his where it is not clear, as another file of the same dir, and while a scene
plays the stand-in's row names it (`dress`, put back by `undress`).

MP1's Chance Time (overlay 0x01) shows each player's character on its side blocks as MP2's does, from the same kind of
file: dir 0x13 file 4, seven 32x32 frames at 8 bits a pixel in one palette of 229 colours, Mario's to DK's, then
Bowser's (file 3 is the middle block's eleven, file 1 the block). So the stand-in's frame showed: Yoshi's lime for
Daisy, Luigi's green for Waluigi. Party Extras' characters' are made as MP2's are but in MP1's way
(`flat_icons::Style::MP1`): one flat colour in a thick dark outline, nothing bare. Waluigi's and Daisy's are
EmotionalDaisy's drawings (#950, `src/drawn_icons.cpp`): made from their heads as the others are (#869), Daisy's was an
orange shape with no face in it, whose features run together at this size. Waluigi's is drawn from the game's own Wario
and Daisy's from its Peach, so no picture is in the program: `DRAWINGS` has where that icon goes, what its yellow or pink
becomes, and the pixels drawn by hand over it (241 of Waluigi's 961 and 97 of Daisy's), and every pixel comes out within
one step of the palette's 32 a channel of the drawing. mp1_guest_dirs (`append_icons`) adds them with MP2's `chance_icons::make` and writes dir 0x13 again after MP1's ROM with the file as
one of its own (none compressed). The palette has room for 26 more colours (255 in all) and the nine icons take 16 of
them. While a scene plays the stand-in's frame in it is its guest's
and DataDirTbl's entry of dir 0x13 names the copy; both are put back as it ends.

A minigame with character files or tables of its own keeps the stand-in's there, as MP2's do, but for a head put on
something else (below). Face Lift draws no character, only a glove each, from a table of files by character
(0x800FC77C, ROM 0x131DBC: dir 0x20's 5-0xA, Mario's to DK's, byte for byte the gloves of MP2's Face Lift, dir 0x31's
0x36-0x3B). The rules screen before it draws the four players' gloves in a row from a copy of that table in its own
overlay (ROM 0x2F3A90). So while a minigame plays the stand-in's row in both names Luigi's file for Waluigi (a white
glove) and Peach's for Daisy (a long, slender one), as in MP2's (mp1_names::face_lift; #360). One of Party Extras' has
Luigi's in the colour of its own hands, as in MP2's too, in the slot's file (append_extra_files; #953).

### MP2's costumes on MP1's models

A party on one of six of MP1's boards wears one of MP2's costumes in MP1's own scenes, and with Costumes in Minigames On
a party on any board with a costume wears it in MP1's minigames too (docs/boards.md, Board costumes). MP1's and MP2's models of one character have one tree of
joints, but MP1 lists it in another order, with other names and other turns at rest, and MP1's motions and its
minigames go by all three. So a costume there (`combined_mp1_costume` in src/costumes.cpp) is MP1's own model, its
joints' order, names and turns kept, with the costume's meshes, textures and joints' places; what is coloured by its
material alone gets a texture of that colour, as Daisy's hair does (`textured_colours`). Daisy's and Waluigi's are
MP3's model in the costume, as on MP2's boards, a copy a slot with that slot's names (`append_costumes`). They are made
as MP1's ROM loads, and stand in the character's dir at 0x9E and 0x9F while the scene runs (`dress_costume`). The coin
bank's board outfits (docs/boards.md) go the same way, from MP2's own model of the character in the outfit's colours.

## The characters' colours

The coin bank sells ten colours for Yoshi (issue 556, `docs/decisions.md`, 89) and five for each of the other seven
(issue 669, 111); the shop is in `docs/menus.md`. This part is Yoshi's, and how all of them get on; the others' is after it. The one
put on is his in all three games, in every scene, whatever Costumes in Minigames says. No scene knows of it: each game
unpacks every file it reads from its ROM in one function (`DecodeData` in MP2 and MP3, `DecodeFile` in MP1), and a patch
of that (`mp1-patches/character_colours.c` and its fellows) hands the unpacked file to `combined_character_file(file,
length)`, which recolours what is his where it lies (`combined_yoshi_recolour`, src/yoshi.cpp). A colour put on or taken off counts from
the next file read. With none on, nothing is looked at.

- **How a file is known.** A model by the names of his textures (c003...), as in all three games. What has no such name,
  the portraits, icons, pictures and the things in his colours (cars, a boat, shells), by a hash of the file
  (`src/yoshi_files.h`). Waluigi's and Daisy's models that stand in for his in MP2's and MP1's scenes bear his face
  textures' names, but have no green in them, and are left alone.
- **What changes.** Colours only: palettes, materials' and corners' colours, pixels. Never a size, a name or an
  attribute, since MP3's loader looks up every texture an attribute names and hangs on one that is not there. A colour
  is taken as a grey with a hue over it, and only the hue is replaced, so the shading and the soft edges stay. His
  greens take the skin's colour and his shoes' red the second one.
- **What stays.** His mouth, his spines and his saddle, red on the Yoshis of every colour (#685; until then they took the
  shoes' colour). All four share one red in his textures, and often the very texels, so the meshes tell them apart
  (`src/model_meshes.h`, with the others' caps and shirts): his shoes are the meshes named `ll2_`, and in one model of
  MP2's faces of the body's. Where a shoe and a spine show the same texels, one's faces are put on others of that red.
  His palettes are full, so the second hue makes the least seen of the near shades give way (`recolour_pixels`), not his
  soles' orange.
  A flat drawing of all of him has no meshes, so there the reds of its lower part are the shoes. The small reds of the
  portraits and icons stay too. The Yoshis who are not the player: MP1's of other colours, and the one whose tongue is
  the rope of a minigame there. The stone faces.
- **Online** it is the host's, as the costumes are, a line of the files the host sends ("Y 2").

`COMBINED_YOSHI=<n>` in the environment puts one on without buying it, for a look: 0 to 9 in src/yoshi.cpp's order.

### The other seven

`combined_character_recolour` (src/character_colours.cpp) does the others in the same place, and by the same rules: only
colours change, in every scene of the three games, and online it is the host's ("K 3 2", the character and the colour).
Yoshi is a skin and shoes; these wear clothes, so a colour is a few pieces each: a cap, a shirt, overalls, shoes and the
cap's letter; a dress, its trim, brooch, crown and hair; a fur, a tie and its letters (`LOOKS`).

- **A piece** is a span of hues in some places (`WEARS`): Mario's red is his cap on the head's meshes and his shirt on the
  body's, and Wario's yellow the same. The meshes tell the two apart in a model, by the texels each shows: past an edge a
  texture's last row goes on (0x2E in its attribute), and does not start again. A lady's hat of her skirt's cloth
  (Peach's explorer hat) is of the skirt. Where two parts of the body show the same texels, or ones within two of each
  other (at a face's edge the game shows the texel past it too), the faces of one are put on a spot only that part shows,
  the nearest to their own shade (`part`, src/model_meshes.h). So are Yoshi's shoes and his red parts, kept four texels
  apart, as a corner's texel and the one blended in past it can both be another part's. A picture has none, so there the
  character's face does: `src/character_files.h` has where the nose and the chin are in each. Wario's yellow is so near his hair
  and skin that its span leaves out the cap's dark outline and the blends at the edges of his W and his shirt: those are
  known by what they are next to (`wario_edges`, issue 745), and a blend turns by how much of each piece is in it.
  The shine on Peach's dress is near white, without a hue, and a brooch at a picture's bottom edge is a sliver of gold:
  both are known by the dress all round them (`dress_spots`, issue 836).
  Donkey Kong's skin is shaded in browns near his fur's: the soles, the lines of his hands, toes, ears and chest are
  paler and his eye sockets and nostrils darker, so the fur's span leaves both out, as it does the orange of his board
  clothes. The line of his lips is the fur's exact brown and is known by being thin: a patch with no thick part is no fur
  (`no_fur`, issue 854). The icons and flat drawings of him on models are too small for that and keep the wide span
  (`DK_PAINTED`).
  Peach's hair is a plain colour of the head's meshes on her own model, but on small ones it is in a texture beside her
  crown (`peach_3`, `peach_8`), so there a deeper yellow than the crown's is hair (`HAIRY`), and on a flat drawing of her
  the rows it is in say so (`hair_of`): a hat's gold is nearly the same yellow and stays.
  A mesh named for no part of a character that shows their face is their head, and its plain colours are looked at too:
  Bobsled Run's seated riders are one mesh of such a name (issue 915), as are the heads on cars and boats.
  A texel no mesh shows is still blended into those beside it, as the games smooth a texture: Luigi's forearm shows a
  spot of two texels, which faded into the green of his overalls around them (issue 868). So such a texel is of the
  piece its neighbours are, where they are all of one (`spread`, src/model_meshes.h). A limb with no texture is a plain
  colour, which the games draw about squared and so purer than the textures beside it: its new one is made as much paler.
- **How a file is known.** A model by its textures' names, a picture by a hash of the file (`src/character_files.h`). A
  strip of heads the Party Extras put theirs into has all its frames drawn again with one palette for all, so no hash of
  its texels holds: each frame has a fingerprint too, whether each of its 8 by 8 fields is lighter than the next
  (`likeness`, src/recolour.h), and one with 3 bits or fewer off is the same head. The heads kept differ in 2 at most
  and those replaced in 6 or more, and a replaced one stays as it is. The models made for Waluigi and Daisy in MP2's and
  MP1's scenes are known by the names they are given, and so are the dolls, cars, riders and the rest made from their
  source's.
- **What stays.** What a minigame gives a character that is no clothes of theirs: vehicles, balls, the suits and boxes
  they hide in, Chance Time's flat signs. Of a drawing on a card, the ground a face has on a minigame's sign or in a
  bubble (`grounds`) and the green shell of the Bowser Suit on it (`of_shell`).
- **In a board outfit** (decision 123) the model is left alone, since the outfit is its colours already, and every
  picture of the character follows it: portraits, small heads, icons, and the flat drawings and signs that are models of
  one card (`drawing`). They get the colours the model gets (`combined_outfit_colours`, src/costumes.cpp), on the
  picture's own pieces. Which outfit is on is asked of the scene that runs (`combined_outfit_on`, src/combined.cpp), so
  in a minigame without costumes (Costumes in Minigames Off) the pictures are in the character's colour, as the model
  there is. With the setting On they are in the outfit also where the minigame draws the character from files of its own,
  which take none (Rockin' Raceway's riders; `docs/boards.md`, The costumes in the party's minigames). The character select's portraits, two a character (`combined_select_portrait`), show the one chosen before
  anybody is dressed in it. MP2's drawings of its costumes stay as they are. Under one of MP2's five what shows of their
  own clothes is in the colour. The Party Extras characters have looks of their own.
- **Board Outfits: Off** (decision 113), chosen for the party, puts none on in a party's scenes, the guests' too (`of_party` asks
  MP3 which scene it is in, also while MP1 or MP2 runs), the Mini-Game Room's from Party Mode among them (decision 136).
  Story Mode, its Mini-Game Room and Duel mode keep them.

`COMBINED_COLOURS=<a digit a character>` puts them on without buying them: 0 to 4 in the shop's order, MP3's character
order (Mario, Luigi, Peach, Yoshi, Wario, Donkey Kong, Waluigi, Daisy), `-` for their own. `COMBINED_COLOURS=01234010` with
`COMBINED_CHARACTERS=6712` and the survey (below) shows them in any guest's minigame.

## A head on something else, found by its name

Some of MP1's and MP2's minigames put a player's head on another model: Tug o' War's Bowser suit (MP1's overlay
0x32, the low model 0x9F), Bash 'n' Cash's, Slot Car Derby's cars, Bowl Over's pins, MP2's tanks. They find the head
among the character model's objects by its name, from a table of six (Mario to DK) in the overlay, or in rows with
the pin's or the thing's own names beside it, in several shapes: pointer tables at MP1's ROM 0x13EF54, 0x1CC58C and
0x233F9C and MP2's 0xCCD10, 0x24535C, 0x26F768, 0x27F2C0, 0x2974CC and 0x3CF2FC, and rows at MP1's 0x145FB0 and
0x2F3E60 and MP2's 0x143FC0, 0x1E1A2C and 0x3BDC90. MP1 compares a 16-bit hash of the name's first 23 characters
(func_8001CD00), so a name must match exactly. The names, Mario's to DK's:

| | Mario | Luigi | Peach | Yoshi | Wario | DK |
|---|---|---|---|---|---|---|
| MP1 | `atama_2` | `Luigi1-atama_2` | `C002_000b-bmerge10_1` | `c003_000-head_1` | `Luigi1-atama_1` | `c005_000-bmerge1` |
| MP2 | `atama_2` | `c001_000-atama_2` | the same | | | |

MP3's Waluigi's head is `c001_000-atama_2` and Daisy's `C002_000b-bmerge10_1` (MP2's Luigi's and Peach's), in each
of their models, whose names chunk (STRG) is the file's last. With a guest's head named as its own, a guest in
another character's slot had that slot's table name nothing in its model, and the thing kept its own head (the suit
Mario's for a Waluigi in Mario's slot). Rather than every table, each guest has six dirs in each game (guest_dirs and
mp1_guest_dirs, `slot_dirs`), one a slot, sharing every file but the models, whose head is renamed to the slot
character's name; the stand-in's DataDirTbl entry is its slot's dir. Every table of every shape then finds the
guest's head under its slot's name.

### A bag on the body

MP1's Grab Bag (overlay 0x1C) hangs each player's bag on the body of the player's low model, found as a head is, by
a name from a table of six in the overlay (func_8002859C, the name's object found by func_80033718). Without the name
the object is -1, and MP1's model process (func_800247FC), drawing the bag by its body's matrix (a model flagged
0x4000), reads that matrix from before the model's objects: a null one with a guest's model, a crash as the game
starts. The body is the object a model's root group is named for (`Root_<body>_group`), and its name differs between
a character's high and low models:

| | Mario | Luigi | Peach | Yoshi | Wario | DK |
|---|---|---|---|---|---|---|
| MP1 high (0x9E) | `karada_2_1_1_1` | `Luigi1-karada_1_2_1` | `C002_000b-cone7_1_1_1_1_1` | `c003_000-yoshi_body_2` | `Luigi1-karada_2_1_3` | `c005_000-cyl1_1` |
| MP1 low (0x9F) | | | | | `Luigi1-karada_2_1_1` | `c005_000-cyl1_1_3` |

(an empty cell the high's). Waluigi's body is `c001_000-karada_1` and Daisy's Peach's. So a slot's dir in MP1 also
names the guest's body as the slot character's model has it, high and low, read from the slot character's own dir
(1, 2, 6, 3, 4, 5) as the ROM is loaded.

MP2's Grab Bag (overlay GrabBag, MP2's minigame 0x07) does the same with a table of six of its own (ROM 0x113B80:
`karada_2_1_1_1`, `c001_000-karada_1`, `C002_000b-cone7_1_1_1_1_1`, `c003_000-yoshi_body_2_3`,
`Luigi1-karada_2_1_1`, `c005_000-cyl1_1_3`, Mario's to DK's). With the guest's own body's name in the stand-in's
slot, Daisy had no bag on the rules screen, Waluigi's hung at his legs and a stray one floated by the title, and in
play neither had one while Luigi, whose body's name is Waluigi's, had two (issue #182); on Linux the game crashed in MP2's func_800B30D0 (from func_800286FC) as the rules screen faded in, 3 runs of 3, and on Windows (Direct3D 12, 4K) nothing was drawn from the rules screen on, its scene staying 0x5F through 75 s of presses, in v0.1.37 and main alike. So MP2's dirs also name the
guest's body as the slot character's high, medium and low models (0xD1-0xD3) have it, read from the slot
character's own dir (2, 3, 7, 4, 5, 6) as the ROM is loaded. The costumes (0xD4-0xDD), the guest in the board's clothes (Waluigi's and Daisy's board costumes, docs/boards.md), keep the guest's own body's name.

The sack itself is dir 0x2F's, a small and a big one a character (files `2 * slot` and
`2 * slot + 1`), drawn at the body's middle. Peach's cut into her hair and her skirt, in MP1 itself as here, and in
every costume (#993). So `append_bags` copies her two as the ROM loads, every point 12 up and 26 back, and `dress_bag`
puts them in the slot of whoever plays as Peach or as Daisy, who is built as she is, while the minigame plays. The
other characters' sacks clear their backs.

### The faces, by name

MP2 changes a player's face by the name of the texture it goes on (func_80025384, Destruction Duet's end, Chance
Time's, and more): from a table at 0x800C9D64, by the model's level and the character, `c00Xn_0_DEF` for the low
model and `c00Xl_0_DEF` for the others (X the character, 0-5), the face picture from the character's dir (0xDF on).
MP3's Waluigi's models name theirs `c300l_0_DEF` and `c300n_0_DEF` and Daisy's `c301…`, so with a guest's model the
name is not found, and with the -1 that leaves, func_8003E4F4 sets bit 0 of the byte before the model's texture table:
in the heap block's header, its next pointer, and the next allocation crashed (a crash at Destruction Duet's end with
Daisy and Waluigi on the same team). So each slot's dir in MP2 also names the guest's faces as its character's
(`c00<slot>l_0_DEF` and `c00<slot>n_0_DEF`), and the face pictures the game puts on them are the guest's own.

## MP1's names in a minigame

MP1's names are 8 bytes each (DK's 4), the NUL among them, so "WALUIGI" just fits. MP1's main data has three tables
of them, a pointer a character, Mario to DK:

| table | names | read by |
|---|---|---|
| 0x800C624C | "MARIO" ... "DK", beside "ALL", "WINS", "LOSES" (0x800CBA40-0x800CBA98) | the "MARIO WINS" banners (0x80077838, 0x80077FC4, 0x8007A0FC, 0x8007A978) |
| 0x800C5218 | "Mario" ... "DK" | many minigames' overlays |
| 0x800C5230 | "Mario " ... "DK    ", spaced to 6 letters | the same |

MP1's Chance Time's overlay (0x01) has its own mixed-case names in its read-only data at ROM 0xE0230, DK's first and
then Wario's to Mario's. (Another set, "DONKEY" and "YOSI", is in the overlay at 0x31BF04, which the combined program
never plays.) The message bank's names (ROM 0xFCB860, messages 0x2C + character and 0x32 + character, "Mario" and its
NUL) are read by the board's code, which plays in the party's end MP1 plays for its own boards, and by a minigame's
pause box, which heads each side's controls with its players' (0x8007B71C on), as the rules screen before it does
(overlay 0x6F, func_800F7C58) where the sides' controls differ (minigames 0x10, 0x11, 0x1F, 0x23, 0x31, 0x32 and 0x36,
by the second message in its table at 0x8010E4F8). A message is read
from the ROM by a copy in RAM of the bank's offsets (0x800D8918 points at it, 0x800D8910 holds the bank's ROM
address): "Waluigi" and "Daisy" go after the ROM as messages of their own, and the stand-in's two offsets point at its
player's while MP1 plays. src/combined.cpp (mp1_names) writes the stand-in's MP3 name over
its slot's name in the three tables as the minigame starts. It also writes it into Chance Time's names in the ROM,
which an overlay is loaded from after the handover. As the minigame ends it puts MP1's own names back.

Two of the banners name players together, 22 units a letter and 11 a space as MP2's. Three winners' (type 19,
func_8007A978, Tug o' War's three) has each on a line of its own, centred at x 80, 160 and 240, so none is beside
another; but WALUIGI's 7 letters came within 3 units of the picture's left side as the first and 8 of its right as the
third, where MP1's own names keep about 25. So the message, as it is made (GMesCreate), moves such a name 22 units in,
by 4 spaces before or after a copy of it, as MP2's names are moved (`mp1-patches/names.c`). Two winners' (type 15,
func_8007A0FC) has them side by side, WALUIGI 12 units from a name of 5 letters, which is enough to read them apart and
stays inside the picture. Of what makes it Trinity plays only Bombsketball (0x2A): minigame 0x08 is unused, and the
Mini-Game House (0x6B) is not in. A test: `COMBINED_CHARACTERS=6767` and the survey with the event `0x4D50012A` in a
2 vs 2 minigame's place, its sides `0x00000101`.

A board's opening (overlay 0x62) names each player in their order from the message bank ("2nd is Belltop."), in a box 8
letters wide (its call at ROM 0x2A4958), enough for a name of 5: the arrow at the box's right side covered the end of a
7-letter one. `CreateTextWindow` (0x8004D930, `mp1-patches/names.c`) makes that box a letter wider for each letter the
longest name has over 5.

Face Lift (overlay 0x0E, ROM 0x12BC20 at 0x800F65E0) draws each player's name in their quarter of the screen, in
full-width Shift-JIS ("ＭＡＲＩＯ", ROM 0x131F2C, DK's 4 bytes then 12 each), through a table of pointers by character
at 0x800FC7AC (ROM 0x131DEC; its code at 0x800F83E4). A full-width WALUIGI and its NUL are 15 bytes, more than a slot,
so the stand-in's pointer is made one to a full-width name of the player's, written over the overlay's uppercase ASCII
names (ROM 0x131F00, 44 bytes, Waluigi's at 0 and Daisy's at 16). Nothing in the overlay reads those, nor their
pointers at 0x800FC794. A test: `COMBINED_CHARACTERS=7463` and the survey with the event `0x4D50010E` in a 4-player
minigame's place (MP3's 0x19); MP1's 0x800F09F4 is 0x0E while it plays.

Some minigames draw the names as pictures, 60x12 in purple and yellow letters, as MP2's (`mp2::NAME_PICTURES`): MP1's
dir 0 files 0x6E + character, Mario to DK, read by the player's character. MP1's own letters make WALUIGI and DAISY
(W, A, L, U, G, I, Y, S and D from MARIO, LUIGI, YOSHI, WARIO and DK), which go after the ROM as it is loaded, and the
stand-in's entry in dir 0's file table points at its player's while the minigame plays, in the ROM and in the copy of
dir 0's table DataRead keeps in RAM (0x800D1304) when dir 0 is the one it keeps. Their readers in MP1's code:

| reader | reads |
|---|---|
| Bash 'n' Cash (overlay 0x10), Grab Bag (0x1C), Crane Game (0x23), Piranha's Pursuit (0x31): the corners' names | file 0x6E + `GwPlayer.character` |
| Mini-Game House (overlay 0x6B), never played in the combined program | the same |
| the results scenes (overlays 0x40 and 0x64), main's 0x8003CAB4 and 0x80051AE0 | a table of 0x6E to 0x73 by character: theirs only while a minigame's swap is in |

## MP1's voices

MP1's sound effects are no SBF0 bank and no ALBank. A sound is an ID in a Hudson FX table ('T3', ROM 0x01832AE0,
0x4AE IDs of 8 bytes: pan, volume, an effect amount (0xFF for a voice, 0 for a sound of the body), a byte with the
priority in its high half and in its low half the one channel the sound plays on (0 any free one), an index into an
array of libaudio ALSounds, the sample rate; or a script when the first byte's bit 7 is set). The table's descriptor
after its entries (ROM 0x01835058) gives the ALSounds' array (411 of them, ROM 0x01835080, 0x13860 bytes with their
envelopes, wave tables, books and loops) and the samples' start (ROM 0x018488E0). The loader (func_8000D65C) reads the
table and the array into the audio heap (0x802E0000, 512 KiB) and makes the array's offsets pointers. The samples stay
in the ROM and are read as they play. The title's, the results' and a few other overlays have a table of their own (ROM
0x01BB8460), and the sound system loads the other when an overlay change switches between them (func_80060AF0). MP1
parks in one of those overlays.

A minigame plays a voice line as `base + character + 1`, as MP3 does (Slot Machine: `addiu a0, a0, 0x44A`). The ID at
`base` is another take, not a character's. MP1 recorded the same lines MP2 did, and the same samples encoded again:

| MP1 (Mario's ID) | MP2's line | MP3's |
|---|---|---|
| 0x443 | 0x0F5 | 0x262 |
| 0x44A | 0x0FC | 0x26B |
| 0x451 | 0x103 | 0x2BD |
| 0x458 | 0x10A | 0x27D |
| 0x45F | 0x111 | 0x286 |

The runs were matched by their waves' lengths and volume envelopes against MP2's (Yoshi's 0x44D is MP2's wave 110, byte
for byte). Some of MP1's characters share a take between runs: Yoshi's 0x446 is his 0x45B, Wario's 0x447 his 0x455
and DK's 0x448 his 0x456. The 0x45F run is scripts. 0x44A is played by Slot Machine, Bowl Over, Hot Rope Jump, Hot Bob-omb, Bash 'n' Cash
and others, and 0x45F by Ground Pound, Ghost Guess, Pedal Power, Hammer Drop and others. The per-player sounds MP1's
minigame code refills at each minigame's start (D_800B89A4) are no voices but the sounds of the player's body, in MP2's
and MP3's order (MP2's voices above; Mario's 0x113, 0x11A, 0x121, 0x128, 0x12F, 0x136, 0x13D, 0x148 and 0x14F).
The first two (0x113 and 0x11A, Mario's) are footsteps, unpitched and 0.1 s loud in an 8 kHz sample of 0.2-0.8 s,
Mario's and Luigi's one sample and Peach's the brightest, which the player's code (0x80005A28) plays as two of its motions
loop (1 and 3: by their lengths a walk and a run); the others are one sample at seven rates, or scripts of one. MP2 has the same samples as
its sounds 0x34-0x4E. MP3's own of each place of the row are the stand-in's there, as its voice lines are.

The Superstar's scene (overlay 0x41) plays from the other table, the title's (omOvlGotoEx picks a table for the
overlay it goes to, at 0x8005E31C: the title's for 0x41, 0x61, 0x63, 0x64, 0x66 to 0x68 and 0x81). Once "YOU ARE THE
SUPERSTAR!" is up its func_800F67EC has the winner cheer, by func_80060468 with `0x99 + character` (Mario 0x99, Luigi
0x9A, ...): in the title's table six voices in a row, at 16 kHz. The main table's 0x99 to 0x9E are other sounds, no
one's voice, so an ID read there says nothing about this scene. Its stand-in's is MP3's winner's line, the one MP3's
own "YOU ARE THE WINNER" plays (boardresult: `0x27E + character`, the 0x27D run above). Without it a Daisy or Waluigi
Superstar cheered in the slot's character's voice (Daisy in Mario's slot as Mario, #311). The other per-character runs
MP1's scenes play that are none of these are its results scenes' (0x40's 0x46E, 0x64's 0x89 and 0x90), which the
combined program leaves for MP3's Results.

src/combined.cpp (mp1_voices) adds MP3's waves to MP1's ROM as it is loaded, to each of the two tables those its lines
play: 38 to the main one, the winner's line's five to the title's (Party Extras' among both). Their samples go after the
ROM, and a new array after them. The main table's new array holds MP1's 411 sounds, then a sound for each of MP3's
waves, then the rest of the old array moved down to make room (each pointer the more for it). The descriptor then points
at the new array and counts 449 sounds. The title's, of 66, counts 71. Sounds of one wave (a line at two pitches, most
of a body's) share its samples and wave table: MP1's audio heap has room for 0x1650 bytes more in the main table's array
and no more, as the sound system's start gives up at the first block that does not fit, and MP1 then waits on a white
screen (`Table::room`; an array that would take more is left out, with a line in the log). While a stand-in plays, MP1's
frames write its IDs in the FX table in the audio heap, all its lines' when the main table is loaded and the cheer's
when the title's is, where they are still MP1's own. Each ID becomes a plain sound, not a script: MP3's wave at the rate
that gives MP3's rate and pitch in one, as an entry has no pitch (12500 Hz for a voice line). A sound of the body has
MP3's volume where MP1's is a script, which has none in its entry. The effect amount, priority and channel stay MP1's
own, a script's too: a voice line is 0xFF 0x62 (priority 6 on channel 2) and a sound of the body 0x00 0x51 to 0x71
(channel 1). A sound started on a channel stops the one there, or doesn't start when that one's priority is higher; the
channel looked at is the entry's own, before the player's step (the second table's) is added to it, so it is the first
player's for all four. Until #782 the lines that are scripts, the 0x45F run and Yoshi's 0x44D, got 0x00 0x51, and in
Grab Bag the sound of the grab (0x297, 0x81: priority 8 on channel 1), still playing as the 5 coins are taken, kept
every stand-in's cry from starting. A line holds its channel until its envelope's end (100 frames for Waluigi's cry, 86
for Daisy's, about 38 for MP1's own), so the same player's next cry within that time starts only once it is over: up to
0.8 s late in a play that forced the thefts. MP3's ending (MP2's voices above) becomes the sound's volume envelope: its
decay time lasts to where the script begins its fade or ends the note, and its release time is three times the fade's
length. (libaudio's release falls evenly in dB, 90 of them by its end, and a script's volume counts as its square: at
three times the length the two are within 3 dB for three quarters of the fade, and the release is 30 dB down when MP3's
is silent.) An envelope's times are in microseconds at MP1's 32000 Hz output, and libaudio divides them by the rate the
sound plays at over that, so each is written multiplied by it. The minigame's end puts MP1's entries back.

A test of the body's sounds, in MP2: `COMBINED_CHARACTERS=6712` (Waluigi in Mario's slot, Daisy in Yoshi's) and the
survey with the event `0x4D500215`, a 1 vs 3 (Shock, Drop or Roll), and the jump button. The ratio a sound plays at is
in the player's slot of the sound player (the pointer at 0x800D58E4).

## MP2 minigames with their own character files

Some MP2 minigames read a file per character of their own, six in a row (Mario, Luigi, Peach, Yoshi, Wario, DK), by
the character's number: the stand-in's file, not its dir, so guest_dirs leaves them the stand-in's. src/combined.cpp
(guest_files) gives Daisy and Waluigi one each in those that draw a character with them. At MP2's ROM's load it appends
the file to the ROM after the guest dirs, and while a minigame plays it points the stand-in's entry in the set's dir at
it (the dir's offset table in ROM, and DataDirInit's kept copy when that dir is the one cached), as guest_dirs does.
The minigame's end puts the entry back.

| Set | Minigames | What it is | Daisy and Waluigi |
|---|---|---|---|
| 0x2A 0x0B-0x10 | Move to the Music, Toad Bandstand, Handcar Havoc (their tables at ROM 0x160388, 0x1A3EB4, 0x190DE8) | 16x16 4-bit heads, no outline | MP3's 0x21 0x0F and 0x0E as they are: 18x18, the same format and layout, with MP3's dark outline (their content fills all 18 rows, so they are not cut down) |
| 0x1B 0x0B-0x10 | Day at the Races | a 32x32 head in a coloured bubble | made at the ROM's load (`guest_bubble`) as EmotionalDaisy drew them (#814): DK's bubble in their colours, with the head of MP3's portrait of them facing right (0x13 0x3D, 0x3C), as the six's face. Named their own (W, D): each bubble names its texture after its character (`111_ruige`, Luigi's), so with Luigi playing beside Waluigi one of the two was drawn for both (#221) |
| 0x19 0x00-0x05 | Bumper Balloon Cars (its overlay's tables at 0x80108520, by the character) | each character's car: one mesh of the car (one 32x128 texture, the flag's colour too) and the character's head in it, told apart by their textures | made at the ROM's load (`with_driver`): Luigi's car without his head (ATR1's 0) and with MP3's Waluigi's low one (8 0xA2) where it was, its greens violet; Peach's without hers (1 and 2) and with MP3's Daisy's (9 3), hair and all (its colour turned to 36 degrees, as MP2 draws a model colour about squared: MP3's own came out red), its pinks light blue. Violet at 262 degrees, apart from Wario's purple (295); light blue at 205, near her jewels', as the balloons are half clear and the floor yellow: a yellow one stood 6-19 from the floor (Lab distance), DK's orange 13-42, the light blue 69 or more. Named their own (W, D). The stand-ins drove (#360) |
| 0x19 0x0D-0x12 | Bumper Balloon Cars | each character's balloon, a 32x32 4-bit picture of a ramp of their colour | made at the ROM's load (`turned_picture`): Luigi's and Peach's turned to their cars' colours |
| 0x43 0x17-0x1C | Driver's Ed (played from the Mini-Game Room) | each character's car: one mesh of the car (texture 0, the character's colour) and the character's head in it (Luigi's 1 and 2, his high model's; Peach's hair and face in model colours, so not to be told by a texture) | made at the ROM's load (`with_driver`): Luigi's car without his head and with MP3's Waluigi's (8 0xA0), its greens violet; and with MP3's Daisy's (9 0x00), tipped back so her hair lies on the boot, its greens light blue, as Bumper Balloon Cars' are. Named their own (W, D) |
| 0x31 0x01, 0x02 | Bumper Balls, Bumper Ball Maze, and their rules screens | every player's ball: one model, whose 32x32 4-bit picture func_80027AC8 swaps by its name for the character's (38mt001-006: Mario's in 0x01, the others' in 0x02) | copies of both files after MP1's ROM (`slot_pictures`): the slot's picture is Mario's with its two parts in the player's own two colours (#953), as MP2's 0x3A 0x06 |
| 0x28 0x03, 0x06 | Skateboard Scamper, Piranha's Pursuit, and their rules screens | every player's board, the same way: a 16x32 picture (27mt003-008: Mario's in 0x03, all six in 0x06) | as the balls |
| 0x31 0x36-0x3B | Face Lift | each character's glove (Luigi's white, Peach's long) | Peach's glove for Daisy, Luigi's for Waluigi |
| 0x32 0x05-0x0A | Shell Shocked | each character's tank, the driver's face and clothes in its textures | made at the ROM's load: Peach's tank with MP3's Daisy face (9 0x00's texture 0), its pinks turned orange, its earrings turquoise and its crown Daisy's (red, a gold and a blue gem, as 9 0x00's texture 4: Peach's is gold with a red and a blue one, #445); Luigi's with MP3's Waluigi's own head (8 0xA0's, below) in place of its driver's, its blue bricks violet. Named their own (W, D): with Luigi playing beside Waluigi, Luigi's tank was drawn for both (#221) |
| 0x30 0x0D-0x12 | Magnet Carta (its overlay's table, by the character) | each character's driver on their kart: face (texture 0) and clothes (1), in their MP2 model's layout | made at the ROM's load: Luigi's with MP3's Waluigi's own head (8 0xA0's, below) in place of its own, for Waluigi; Peach's with MP3's Daisy face (9 0x00's 0), her dress's pinks orange, her earrings turquoise, her yellow hair auburn and her crown Daisy's red, as the tank's, for Daisy. Named their own (W, D). The stand-ins' heads rode the karts (#221) |
| 0x27 0x0E-0x18 (even) | Archer-ival | each character's archer, in their MP2 model's layout | made at the ROM's load: Luigi's with MP3's Waluigi overalls (8 0xA0's texture 1) in its texture 0, for Waluigi; Peach's, her pinks orange and her crown Daisy's red, for Daisy. Named their own (W, D) |
| 0x27 0x0F-0x19 (odd) | Archer-ival | each character's archer again, with the quiver | made at the ROM's load: Luigi's with MP3's Waluigi overalls (8 0xA0's 1) in its texture 0, for Waluigi; Peach's with MP3's Daisy textures 2 and 3 (9 0x00's, the layout of its 0 and 1), for Daisy. Named their own (W, D) |
| 0x27 0x00-0x05 | Archer-ival | each character's target board, a 32x48 picture of them running on wood (`mato_<x>_DEF`; every board but Mario's also holds Mario's, `mato_m`) | made at the ROM's load: Luigi's turned, greens violet and blues near black, for Waluigi; Peach's turned, pinks orange and the yellow hair auburn, for Daisy (the wood, about 30 degrees, stays). Named their own (W, D). The stand-ins' boards stood instead (#221) |
| 0x4A 0x18-0x1D, 0x24-0x29 | Torpedo Targets (its overlay's tables, one for each side) | each character's head in their sub's hatch: Luigi's textures are Filet Relay's penguin's (0x26 0x0E's 1 and 2) byte for byte, Peach's Bobsled Run's rider's (0x29 0x19's) | made at the ROM's load as those are: MP3's Waluigi's own head (his low model's, 8 0xA2's, below) in place of Luigi's, for Waluigi; Peach's as Bobsled Run's Daisy rider, for Daisy. Named their own (W, D). The stand-ins' heads were in the subs (#221) |
| 0x20 0x02-0x07 | Crane Game (its overlay's table at ROM 0x155B20, 8 bytes a row by the character; 8-0xA the prizes that are no one's) | each character's doll in the machine: MP1's dir 0x36 files 2-7 byte for byte | made at the ROM's load as MP1's are (Crane Game's dolls, below): Luigi's with a violet shirt and cap, near black overalls and the L a Γ, for Waluigi; Peach's with auburn hair, orange pinks and turquoise blues, for Daisy. Named their own (W, D). The stand-in's doll stood in the machine (#273) |
| 0x1E 0x0B-0x10 | Bowl Over | the pin a player stands as, low-poly, in model colours alone, with the skeleton its head is put on | made at the ROM's load: Luigi's indigo pin, its green bands turned violet and all its violet then lighter (else it is Luigi's colour, and where the two stand together they read as one pin), for Waluigi; Peach's, its pinks orange-yellow, for Daisy |
| 0x1E 0x12-0x17 | Bowl Over | a striped pin of each character's, drawn in the bowler's far view in place of the pin a player stands as: one 16x64 texture of stripes shared by all six, each pin's UVs on its own character's stripe, and model colours | made the same way: Luigi's, its greens (stripe and model) violet and its violet lighter, for Waluigi; Peach's, its pinks orange-yellow and its yellow hair auburn, for Daisy. All six name the texture alike (`114_pin0_DEF`, its palette `114_pin0`), and of the models loaded together MP2 draws one's texture for all of a name, so the made ones' names end in a letter of their own (W, D) |
| 0x2D 0x1B-0x20 | Speed Hockey | each character's car: a small posed body (head, torso, gloves, shoes) in their low model's textures | made at the ROM's load: Peach's car with MP3's Daisy's textures, Luigi's with Waluigi's face, colours and cap; their textures named their own (W, D) |
| 0x2D 0x09-0x1A | Speed Hockey (its overlay's list at 0x80106B08, three by the character: 0x09 + 3 * character + 0-2) | each character's three motions in their car, of its body's joints | Luigi's for Waluigi, Peach's for Daisy, as their cars are made from those |
| 0x32 0x0C-0x11 | Shell Shocked | each character's shell, one colour ramp | made at the ROM's load for each slot: the slot's own shell with Mario's red ramp turned orange-yellow for Daisy, violet (bluer than Wario's purple) for Waluigi |
| 0x32 0x14 | Shell Shocked | the hits a player can still take, as shells in the corner of their view: one picture of 28 frames (40x32, 8 bits a pixel, one palette of 254 colours), 1 to 4 shells for each character by the slot, then Bowser's | a copy after MP2's ROM (`shell_icons`): the slot's four frames are Mario's with his red turned to the colour of the guest's shell above, put in the palette's entries that slot's frames alone use (16 for Yoshi's to 31 for Luigi's), so no other player's change. The slot's own colour stood there, Daisy's green in Yoshi's (#546). Party Extras' characters' are made the same way, in their tank's colour (#634) |
| 0x3A 0x06, 0x07 | Bumper Balls (overlay 0x2A), and its rules screen | every player's ball: one model, whose 32x32 4-bit picture func_8002BB4C swaps by its name for the character's (152_01a-f: Mario's in 0x06, the others' in 0x07) | copies of both files after MP2's ROM (`slot_pictures`): the slot's picture is Mario's with its two parts in the player's own two colours, for Waluigi, Daisy and Party Extras' characters. The slot's colour stood there, another one each time they took another slot (#953) |
| 0x3F 0x0B, 0x0C | Skateboard Scamper (overlay 0x2F), and its rules screen | every player's board, the same way: a 32x64 picture (m159_00-05: Mario's in 0x0B, all six in 0x0C) | as the balls |
| 0x42 0x06-0x0B | Sneak 'n' Snore (overlay 0x32's func_80106EA4 makes 0x42 6 + the character) | each character's player model, a light one of the full model's skeleton, textures and names | MP3's low models as they are (Waluigi's 8 0xA2, Daisy's 9 0x03): the stand-in's (Luigi's 29 joints under Peach's motions of 35) was drawn mangled, and a game crashed at the close-up of a guest's win (#79) |
| 0x42 0x00-0x05 | Sneak 'n' Snore (by character: the overlay's jump table at ROM 0x253A60) | each character's barrel: striped wood (texture 0) and a black emblem stamped on its lid (2), in the character's colour (Luigi's greens, Peach's crimson, Wario's purple) | made at the ROM's load: Luigi's with its greens a bluer violet than Wario's and the cap's L turned upside down (a Γ: the 5x5 of it at 9, 13 of texture 2, a Source's flips), for Waluigi; Peach's, its crimson gold under the crown, for Daisy. Named their own (W, D), as the six name their textures alike |
| 0x26 0x07-0x0C | Filet Relay (its overlay's table at 0x80109274, a row of 16 bytes a character: penguin, penguin, head) | the heads on its progress bar, the files of 0x2A 0x0B-0x10 byte for byte | MP3's 0x21 0x0F and 0x0E, as for 0x2A |
| 0x26 0x0D-0x12 | Filet Relay (the same table) | each character's penguin: one body (19 objects), its two suit colours COL1 0 and 1, the character's face (texture 1) and the side of their head (2: Luigi's cap and overalls, Peach's hair and earring) in their MP2 model's layout, named after the character (c001n_0) | made at the ROM's load: Luigi's with MP3's Waluigi's own head (his low model's, 8 0xA2's, below) in place of its own and a violet suit, for Waluigi; Peach's with MP3's Daisy face and hair side (9 0x00's 0 and 4), an orange suit and auburn hair, for Daisy. Named their own (W, D) |
| 0x23 0x0D-0x12 | Look Away (its overlay's table at 0x80106748, by the character) | each character's head alone, the face pictures (its table at 0x80106760, of the character's dir) put on its face texture: Mario's and Luigi's the head mesh of their high model at rest, Peach's another make of hers, 1.3 times as big and set lower | made at the ROM's load for each slot (`slot_head`): the guest's high model in their dir of the slot (its head and face named the slot character's), every part its root holds but the head's hidden, the head at rest, and its motions (MTN1, a pose a joint, which would scale them back) left out. Waluigi's at the root's place, of his model's own scale, as Mario's; Daisy's where Peach's is and of its scale, her two hair joints (`cone7_2_1_group`, the long `cone7_3_1_group` it holds) turned and scaled as Peach's head here has them, folded in (`hair_folded_like`). A group is hidden by a scale of 0, a mesh by its faces, each one's corners all its first (`hide_faces`): MP2 draws a mesh without its own transform, so the torso, a mesh right on the root, still showed, black inside Waluigi's head and as a thin spike through Daisy's crown, as Baby Bowser's shell and Belltop's vest did on Party Extras' heads (#818). The stand-in's head showed the guest's face (#178); Daisy's hair, at her model's rest, stood out behind her head as a long spike when she turned it (#222) |
| 0x23 0x13-0x24 | Look Away (its overlay's table at 0x801066E0, three by the character: 0x13 + 3 * character + 0-2) | each character's faces of the minigame's own: the one a head turns with (index 13 of the 16 the overlay reads for a player at 0x80106AE0), and the two the top player's mouth takes in turn with the first face as it calls (14, 15). Each a strip of three frames of one look (open, half shut, shut), 64x192 at 4 bits a pixel | made at the ROM's load for each slot (`face_strip`): the slot's strip with MP3's face of one frame in each frame, and its palette. Waluigi's wide eyes (8 0xAA), open mouth (8 0xA8) and teeth (8 0xA5); Daisy's open eyes (9 0x25), her smile (9 0x27, a strip of three as it is) and her round mouth (9 0x24). The stand-in's showed: Daisy with Luigi's eyes and moustache, Waluigi with Yoshi's green (#222) |
| 0x29 0x17-0x1C | Bobsled Run | each character's rider in the sled once seated: the head alone, under a root at the seat, its face (texture 0) and the side of the head (1: Luigi's cap, Peach's crown) | made at the ROM's load: Luigi's with MP3's Waluigi's own head (8 0xA0's, below) in place of its own, for Waluigi; Peach's with MP3's Daisy face (9 0x00's 0, 64x64, sampled to the rider's 48x48), auburn hair, turquoise earrings and Daisy's red crown, as the tank's (#445: it stayed Peach's gold), for Daisy. Named their own (W, D). The stand-in's rider showed once seated (#180) |
| 0x29 0x1D, 0x21 + 5 * character | Bobsled Run | the rider's seat and ride motions, of the rider's root and joints (1-3, the push and jump, are the player model's and left as they are) | Luigi's for Waluigi, Peach's for Daisy, as their riders are made from those |
| 0x29 0x0D-0x12 | Sky Pilots and Bobsled Run (their overlays' tables, by the character) | the heads on its progress bar, 16x16 at 4 bits a pixel, facing right | MP3's 0x21 0x06 and 0x07 as they are (MP3's of the same layout, 0-7 by MP3's character). The stand-in's head was on the bar (#183) |
| 0x46 0x05-0x0A | Dizzy Dancing (its overlay's list at 0x80107814) | each character's stagger while dizzy: a whole model with a motion (MTN1) made for its skeleton, of which only the motion shows | Luigi's for Waluigi, Peach's for Daisy, their textures named their own (W, D), as Mecha-Marathon's below. With the stand-in's motion on her joints Daisy walked on her hands (#332) |
| 0x35 0x22-0x27 | Mecha-Marathon (0x1F6DA8's rows, below) | each character's winding up of their Fly Guy, a file of the same kind | the same. Daisy's was Peach's own file (#223), and its textures are named as Peach's model's (`c002l_0_DEF`), so a Waluigi in Peach's slot, whose face has that name too, was drawn with Peach's face (#332) |
| 0x35 0x10-0x15, 0x16-0x1B, 0x1C-0x21 | Mecha-Marathon | each character's Fly Guy: three pictures in their colour, with a gold belt | made at the ROM's load (`turned_picture`): Luigi's turned violet, Peach's orange-yellow |
| 0x40 0x00-0x05 | Slot Car Derby | each character's car, its body (texture 0) and tyres (1); the head on it is the player's own, found by its name | made at the ROM's load: Luigi's with its teals violet (bluer than Wario's purple), Peach's with her pinks orange-yellow (yellower than DK's brown). Named their own (W, D) |
| 0x1A 0x06-0x0B | Rakin' 'em In | each player's machine, a 32x128 picture in their colour, its lamps gold | made at the ROM's load (`turned_picture`): Luigi's turned violet, Peach's orange-yellow |
| 0x1A 0x13-0x18, 0x19-0x1E | Rakin' 'em In (its overlay's list at 0x80106F78, two by the character) | each character's two motions at the levers, of that character's joints (Peach's 16, Luigi's 13) | Peach's for Daisy, whose model has those joints. Waluigi's are Luigi's with what they leave to the model at rest written in from Luigi's (3 0xD1; `posed_motion`): the angles of the knees and feet (joints 7, 8, 10, 11), the root's height and its scale. Luigi's rests on straight legs, MP3's Waluigi's (8 0xA0) in a crouch and 1.2 times as big: his legs folded under him and his gloves were above the levers, which stand where they do for everyone. So he is Luigi's size in this minigame. With the stand-in's Daisy held one arm up beside a lever nobody had hold of (#497) |
| 0x41 0x21-0x26 | Shy Guy Says | each player's balloon, one 16x16 ramp of their colour | made at the ROM's load: Luigi's turned violet, Peach's orange-yellow, between Wario's yellow and DK's orange. Named their own (W, D) |
| 0x4A 0x1E-0x23, 0x2A-0x2F | Torpedo Targets (a set each side) | each character's head in their sub's hatch as the other team sees it, from a distance: a few faces in model colours, no texture | made at the ROM's load: Luigi's green cap violet, Peach's yellow hair auburn |
| 0x4C 0x03-0x08 | Deep Sea Salvage | each character's sub: the hull (textures 1 and 3; its windows are 1's pale blue) and the nose (2) | made at the ROM's load: Luigi's blue hull and green nose violet; Peach's pink hull orange-yellow and its magenta nose turquoise, as DK's hull is orange and Wario's nose yellow. Named their own (W, D) |
| 0x2C 0x18-0x1D, 0x1E-0x23 | Sky Pilots (the same tables) | each character's pilot and passenger: their MP2 low model posed on the glider, its joints where the model has them and turned (the pilot without legs, skirt or Peach's long hair; the passenger the head alone), and a sway of 20 frames (MTN1) | made at the ROM's load (`posed_rider`): MP3's low model (Waluigi's 8 0xA2, Daisy's 9 0x03, named as Luigi's and Peach's) posed as Luigi's rider for Waluigi and Peach's for Daisy (below). The stand-in rode in the glider (#183) |

Day at the Races' bubbles of Daisy and Waluigi (`guest_bubble`): the drawing is made of the games' own pictures, so what
is kept here is where each goes (`GuestBubble`), and no picture. DK's bubble (8-bit, as Mario's, Peach's and Wario's are)
has its outline, the ring inside it, that one's blend and its inside as the colours 1 to 4 of its palette, which become
the guest's; every other pixel, the old head, becomes the inside. The head is MP3's 32x32 portrait's without the body, 4 or
5 of its rows and columns left out, a row of a table for each row of it, and Daisy's outline has 24 points drawn by hand.
The palette grows from 17 colours to about 150, the head's own. Against the drawing every pixel of both heads is the same,
and 25 and 6 of the 930 differ in the blends of the ring. A character colour or an outfit (character_colours.cpp) goes on
the head as on their own pictures, whoever's bubble it is.

The Party Extras' bubbles (`bubble_with`): a bubble's own colours are those of its top and bottom four rows. Its ring
is what a flood from the clear border reaches through those colours; everything else, the old head, becomes the
bubble's inside colour (its pixel at 3, h/2), keeping the head's bounding box. The character's small head goes in
centred on that box, in the palette slots the bubble does not use, its colours merged pairwise, the closest first,
until they fit (Luigi's bubble is 4-bit, 16 colours; Peach's 8-bit). The file is written uncompressed.

Shell Shocked's and Bowl Over's files are made (`made`) from the stand-in's MP2 model, a FORM file (chunks from offset 12: BMP1
textures, PAL1 palettes, COL1 material colours). A Source's swaps put an MP3 model's texture (MP3's file uncompressed:
its models are slide-compressed) in place of one of the same size and depth: its pixels as they are, its colours
merged pairwise, the closest first, until they fit the target's palette. Its hues then turn a hue range in a
texture's palette, or in COL1 (texture -1), to another hue, scaling saturation and brightness; greys are left alone.
A COL1 colour draws about squared (its green to red 0.40 shows as 0.16), so a hue between red and yellow shows
redder than it is: Daisy's hair is turned to 36 degrees to show MP3's auburn, about 22.
The file is written uncompressed. The tank's UVs are the stand-in's, so a swapped face must share its layout: MP3's
face textures are 64x64 like the tanks'. The shells are
`Recoloured`, one file a guest for each slot: the minigame finds a shell's parts by names that are the slot's
(STRG's "ball1" in Mario's, "ball2" in Luigi's, and their groups'), and Mario's shell in Luigi's slot crashes as the
minigame loads. So each slot keeps its own file, Mario's ramp texture (1) copied in and turned.

Where a file is a character's head on something else's body, a face put on the stand-in's mesh is right only as far as the
two heads are alike. Waluigi's face on Luigi's head had Luigi's round nose and ears, no hair at the back or sides, and
eyes, moustache and grin where Luigi's mesh puts its own features, not his (#221, #222, #331). So a Source with a
`head` (`Head`, `with_head`) puts MP3's Waluigi's own head there: the mesh `c001_000-atama_2` of his high model
(8 0xA0, for Bobsled Run, Shell Shocked and Magnet Carta) or his low one (8 0xA2, for Filet Relay and Torpedo Targets,
whose heads are of the low models' detail), with its textures. In the made file the head's faces give way to MP3's and
its vertices too, the later faces' and objects' numbers moved along; the head's own textures become MP3's first ones,
in MP3's names (a character's colours go by them), and those MP3's head has more of are added after the last. Nothing else in these files draws of the
head's textures. A `Head` says where the head goes in the mesh's own space: the size, the pitch in degrees and the
offset between Luigi's head there and the same head in his MP2 player model (3 0xD1, 0xD3), found by a least squares
fit of the two (the vertices match to about 2 units of a head 60 high). The size is that times 1.2, the scale MP3's
Waluigi's model has at its root.

Sky Pilots' riders (`posed_rider`): each rider object stands for the low model's of its name, else for its one object
of the same part ("kyara-atama_4" for "c001_000-atama_2": the name without its prefix, "_group" and last number).
The model's root takes the rider's root's position, rotation and scale; each group the rider's rotation but its own
position, so Waluigi's longer arms stay his; the group the rider's root is the part of (a passenger's head) is put at
rest under it; every other object is scaled to nothing, and the torso, a mesh right on the root, hidden by its faces as
in Look Away's heads (a passenger's). The model's motions (MTN1) give way to the rider's, each moved
to the model's joint of its name (a motion's first u16 is its joint, a STRG index). The textures stay MP3's.

Speed Hockey's cars (`daisy_car`, `waluigi_car`) are each character's MP2 low model's textures on a body of the car's
own, so a guest's is the car of the one who looks the most like them, rebuilt chunk by chunk (FORM's layout is in the
code) and written uncompressed:
- Daisy: Peach's car (0x1D). Each texture becomes MP3's Daisy low model's (dir 9 file 3, which has Peach's layout) of
  the same size: face, crown, dress. The 4x32 strip, the gloves' and dress's, stays Peach's with her pink made Daisy's
  yellow, as Daisy's strip has skin where the car has gloves. The hair's three COL1 yellows become her auburn, and what
  of the hair hangs below the face is pressed up to 15%, a bob.
- Waluigi: Luigi's car (0x1C), the slim one: MP3's Waluigi is built on Luigi's skeleton (his low model, dir 8 file
  0xA2, has the car's objects by name), and on Wario's squat car he was squashed. Its face texture becomes his low
  model's 0x1F, drawn on the face's front from straight ahead (each front face's UVs from its corners' x and y across
  the front), the nose box his pink (a 16th colour in a corner of the face the front never samples) and the rest of
  the head (ears, sides, jaw) his skin. Its body texture's greens become his purples, the blues his black, the shoes
  orange, the hair and skin his; the cap's front shows the texture turned a quarter, so the L mirrored across its
  circle, in yellow, is his Γ.
- Both are then named their own (`own_named`, the names ending in W and D): of the models loaded together MP2 draws
  one's texture for all of a name, so with Peach in the game Daisy's car, still named as Peach's, and Peach's
  wore one dress between them: Daisy in Peach's pink (seen in v0.1.41) or Peach in Daisy's yellow.

Testing them (a frame dump with `COMBINED_CHARACTERS=6767,COMBINED_MP2=2`; stderr names each file it swaps,
"MP2's Mario's file 0x2A000B is Waluigi's"):
- Move to the Music (1 vs 3), Toad Bandstand, Handcar Havoc and Speed Hockey (2 vs 2): `COMBINED_MP2_MINIGAME=` the
  one's ID (Speed Hockey 0x20: its explanation is 0x800FA63C = 0x60, as for every ID from 30 up). MP3
  picks the kind from the status boxes' colours (`mbStatusData[i].spaceType`, 0x801057E0 + i * 0x6C + 4, the
  colour a landing copies from `GwPlayer[i].color`), so a plan forces a 2 vs 2 by poking those words to 0x01000000,
  0x01000000, 0x02000000, 0x02000000 every 0.5 s through the last player's turn (`GwSystem.current_player_index`,
  the low byte at 0x800CD064, is 3). Keep the next byte (uiVisible) 0: a 1 there holds the round's end, and no
  minigame comes. Poking `GwPlayer[i].color` does nothing, as a landing has already copied it.
- Shell Shocked (4-player): `COMBINED_MP2_MINIGAME=0x27`, the same pokes with all four words 0x01000000.
  Or the survey (above) with the event `0x4D500227` in a 4-player minigame's place; MP2's 0x800FA63C is 0x22 while it
  plays. The corner of each view has the hits left as shells, in the colour of the player's shells.
- Sneak 'n' Snore (4-player): `COMBINED_MP2_MINIGAME=0x37` (overlay 0x32), the same pokes with all four words
  0x01000000.
- Bowl Over (1 vs 3): `COMBINED_MP2_MINIGAME=0x0F`, the same pokes with 0x01000000 for the first word and 0x02000000
  for the other three: the three pins are the stand-ins of players 1-3.
- Filet Relay (1 vs 3): `COMBINED_MP2_MINIGAME=0x17`, the same pokes as Bowl Over: the three penguins on the rules
  screen and in the race, and the heads on the bar, are players 1-3.
- Bobsled Run (2 vs 2): `COMBINED_CHARACTERS=6371`, `COMBINED_MP2_MINIGAME=0x1B`, the 2 vs 2 pokes: Waluigi and Yoshi
  in one sled, Daisy and Luigi in the other; the riders once seated (from about 4 s) and the heads on the bar.
- Look Away (1 vs 3): `COMBINED_CHARACTERS=6731` and the survey (above) with the event `0x4D500214` in a 1 vs 3
  minigame's place (MP3's 0x01) and its groups `0x00010101`: Waluigi is the one at the top, Daisy, Yoshi and Luigi
  the three below; MP2's 0x800FA63C is 0x13 while it plays.
- Sky Pilots (2 vs 2): `COMBINED_CHARACTERS=1367` and the survey with the event `0x4D50021F` in a 2 vs 2 minigame's
  place (MP3's 0x0B; its 1 vs 3 ones are 0x01-0x0A, its 2 vs 2 ones 0x0B-0x14) and its sides `0x00000101`: Waluigi and
  Daisy fly one glider, Luigi and Yoshi the other (with `1376` Waluigi is the passenger, his head alone); MP2's 0x800FA63C is 0x1C while it plays.
- Day at the Races (Battle): `COMBINED_CHARACTERS=6712` and the survey with the event `0x4D50020B` in the Battle minigame
  0x2A's place: the bubbles are on the rules screen and in the race; MP2's 0x800FA63C is 0x0C while it plays.
- Day at the Races and Face Lift (Battle), from a board: `COMBINED_BOARD=mp2-western-land,COMBINED_BOARD_START=42,
  COMBINED_BOARD_HAPPEN=1` (a Battle space) and `COMBINED_ROULETTE=2:0x0B/2:0x0B/...` (or 0x0C), one per roulette slot, eight.

A Bowl Over pin wears its player's head: the head of the character's own low model (its dir's 0xD3, so MP3's for a
guest), joined to its pin (0x1E 0x0B-0x10, the pin's skeleton in it) by two names from a table in its overlay (ROM 0x143FC0, 72
bytes a dir, Mario's 2 to Peach's 7: the dir, the pin's file, the head bone's name, the pin's face dummy's), found
by the row's dir. A guest's dir of the slot names its head as the slot's character's (A head on something else,
above), but its pin is Peach's or Luigi's (each pin's dummy has a name of its own: Mario's `114_Bowring0-kaodamy_4`,
Luigi's `114_Bowring1-kaodamy_2`), so while Bowl Over plays a stand-in's entry takes Peach's or Luigi's dummy's name
(`bowl_over_heads`), and the ROM's back after. A Party Extras character's pin is Luigi's in any slot, so its entry takes
Luigi's too (Baby Bowser's as Mario had no head, #757). With the wrong dummy's name the pin's face dummy is drawn as a bare
box. Its rules (the explanation's overlay 0x5F, ROM 0x3AB9A0 at 0x80102800) stand the pin players' pins, heads on,
by a table of their own (ROM 0x3BD0E4, at 0x80113F44: 12 bytes a character, Mario's to DK's, the pin's file 0x0B on
and pointers to the head bone's and the dummy's names), so a stand-in's row there takes Peach's or Luigi's dummy's
pointer too; else the rules show its pin without a face. A head
lags its pin as the pin moves, MP2's own characters' as much as the guests'. Its pins' own table (ROM 0x144170)
is in dir order too, 0x12, 0x13, 0x15, 0x16, 0x17, 0x14: by character number, the pins are 0x12-0x17 in order.

Two of MP2's minigames read a row of their own a character in a table of the overlay's (in the ROM, DMA'd with it),
not a file: Shy Guy Says (0x36) the names of the hand bones each player's flags hang from (ROM 0x24D6D8, 0x40 bytes a
character, `c001_000-migi-te2_2` Luigi's) and the flag files (ROM 0x24D858, 0x10 bytes a character), and
Mecha-Marathon (0x29) each character's wind-up files (ROM 0x1F6DA8, 8 words a character: its word 1 dir 0x35's
`0x22 + character`, a FORM with the wind-up's MTN1 made for that character's skeleton, and word 6 the character dir's
0x55 or 0x56). A guest's model has its source's skeleton (Luigi's, Peach's), so the stand-in's row named bones it
does not have (the flags fell to Waluigi's feet, or were not drawn) and wound it up with the stand-in's joints
(Daisy bent double, Waluigi sunk into his Fly Guy) (#223). While each plays `stand_in_rom` copies the source's row
over the stand-in's (`source_rows`, from the ROM's own rows; Shy Guy Says' hand names alone, and Mecha-Marathon's but
its word 1, whose file `guest_files` makes the source's), and the ROM is put back after. Shy Guy Says' flag files (dir 0x41, `4 * character` + 0-3, a gloved hand holding a flag) are four sets of
`guest_files`: Luigi's cuff is his shirt (`c001l_1`), so Waluigi's are made as his archer is (MP3's overalls texture),
and Daisy's are Peach's turned as her archer is. Stderr's "Shy Guy Says (hands): MP2's character 0's are Waluigi's
source's" and "MP2's Mario's file 0x410000 is Waluigi's (Shy Guy Says (flag hands))" say it ran. Tests: `COMBINED_CHARACTERS=6767`,
`COMBINED_MP2_MINIGAME=0x36` (or 0x29), the 4-player pokes above. A name two models share shows only where one guest
stands in for the other's source: `COMBINED_CHARACTERS=7136` has Waluigi in Peach's slot beside Daisy.

Shy Guy Says' rules page (overlay 0x60, ROM 0x3BDF60, at 0x80102800) shows the players with their flags too, by tables of
its own: `func_8010FA50` hangs each flag model by the name of a hand in the player's model (ROM 0x3CF47C, two pointers a
character) and of the hand in the flag model (ROM 0x3CF4AC, the same but for Wario, whose flag models all name one hand).
With the stand-in's names there, a guest's or an extra's hands were empty on that page alone (#758). The names are in one
room (ROM 0x3CFEE0, 0xE8 bytes) with no space for more, so `shy_guy_says_rules` fills it anew with those of the four who
play, from the minigame's table once `shy_guy_says_hands` has been over it, and points their rows there. An extra's flag
models are made from Luigi's and keep his names. Stderr's "Shy Guy Says' rules: the players' hands" says it ran.

The survey (above) plays any of them at once, in the place of one of MP3's of its kind: 4-player ones in 0x19's, 1 vs 3
in 0x01's, 2 vs 2 in 0x0B's, Battle ones in 0x2A's. `COMBINED_CHARACTERS=6712` has Luigi and Peach beside the guests, so
what was made from theirs stands next to it. MP2's Mecha-Marathon is the event `0x4D500229` (its 0x800FA63C 0x25 while
it plays), Slot Car Derby `0x4D500235` (0x30), Rakin' 'em In `0x4D500209` (0x0A), Speed Hockey `0x4D500220` (0x1D), Shy Guy Says `0x4D500236` (0x31),
Torpedo Targets `0x4D500243` (0x3A) and Deep Sea Salvage `0x4D500248` (0x3C).

Left as they are, being no character's: Coffin Congestion's 0x13 0x05-0x0A, dirs 0x14, 0x21 and 0x28, Face Lift's
models and faces (0x31), Rakin' 'em In's 0x1A 0x0D-0x12, Bowser's Big Blast's stands and plungers (0x49 0x03-0x0F),
the Bloopers (0x3A, 0x3B), the fruit (0x3D), the podiums (0x34) and Slot Car Derby's balloon (0x40 0x18).
The results screen's portraits are MP3's own. Crazy
Cutters has no table of six of its own (Magnet Carta's and Torpedo Targets' heads are their own files, above). Rows of
motions a character: the duels' (Desert's Quick Draw Corks, Pirate's Saber Swipes) were looked at in a frame dump from
the Mini-Game Room and are right, as Bob-omb Barrage's are; Rules Land's and the Minigame Coaster's are never played
here, as the program boots MP2 for its minigames and boards alone, never its menus' modes.

Bumper Balloon Cars' test: MP2's minigame 0x08 (overlay 0x09), a Battle one, in the place of MP3's Battle minigame
0x2A (event 0x4D500208), `COMBINED_CHARACTERS=6712` for both guests beside Luigi and Peach, whose cars theirs are made
of; stderr's "MP2's ...'s file 0x19... is Waluigi's (Bumper Balloon Cars (cars))" says it ran.

A frame-dump plan to an MP2 duel: the room's (docs/menus.md, Testing) with `COMBINED_ROOM_ALL=1`, A about 17 times to
open the Duel shelf, R to MP2's page, d for each book along, A, A (View Rules), then until MP2's omovl (0x800FA63C)
is the duel's overlay (0x3F Quick Draw Corks, 0x42 Saber Swipes), Enter, and A every 2 s through its text.

### Rock, Paper, Mario's Mario and Peach

Bowser Land's duel (minigame 0x40, overlay 0x4A) brings Mario, Peach and Bowser out of its pipes, whoever plays:
`func_80102CA0` makes them by rows 0, 2 and 6 of MP2's model table (0x800CB160) and three lists of motions of its own,
which name Mario's dir 2, Peach's 7 and Bowser's 8. With someone else in Mario's or Peach's slot that dir was theirs, so
picking Mario brought out Toad, and Peach Belltop (#953). `pipe_characters` (src/combined.cpp) gives that row and list
another dir's number while the duel plays, 0x41 or 0x45 (Shy Guy Says' and Looney Lumberjacks', which it has no file
of), and points that dir at the character's own in the ROM. The duellists are of rows 0x60 to 0x65, so they stay who
they are. No other minigame makes a character by those rows. Stderr's "Rock, Paper, Mario: the pipe's Mario is MP2's
own" says it ran.

The one out of the pipe speaks too, by fixed sounds: a winning Mario 0x103 as he comes out and a losing one 0x111 as he
goes, Peach 0x105 and 0x113, Bowser 0x123 and 0x124. Mario's and Peach's are of two lines that MP2's voices (above) point
at a stand-in in their slot, so Mario spoke with Daisy's voice (#1084). They can't just be left his: the duel's winner
cheers with 0x103 and their character too, by their motion's sounds (func_80073124), and Daisy would cheer as Mario. So
`pipe_characters` moves a stand-in's two to the lines 0x1B8 and 0x1DF, which nobody says in this duel
(`guest_voices::move`), and a player's line (func_800797DC, `mp2-patches/voices.c`) asks `combined_voice` for its sound;
the fixed ones call func_8007975C themselves and get the slot's own. To test it, record the sound (`SDL_AUDIODRIVER=disk`)
of a duel the pipe's Mario wins for a Daisy in Mario's slot: his voice as he comes out, hers at "DAISY WON!".

A test is the survey with the event `0x4D500240` in a Duel's place (MP3's 0x31), its groups `0x01020002` (player 3
against player 1), `COMBINED_CHARACTERS=7016,COMBINED_EXTRAS=-045` (Daisy, Toad, a Baby Bowser, Belltop), MP2's
0x800FA63C 0x4A while it plays, then B for Peach and A for Mario.

### Lights Out's light on Waluigi

In Lights Out (overlay 0x15) the dark leaves a round light at each player who carries a bulb: `func_8010B648` projects
the point 75 over their feet, the same for every character, and the light is 64 of the screen's 240 lines across, about
56 of them clear. The game's own cuts the top of a tall bearer's bulb: Luigi's shows from about 60 to 80% of its glass
when he holds it over his head. Waluigi is a fifth taller, so his was over the light, the near side of the room worst:
glass from 24 to 50 lines above the light's middle, which reaches 28 (#575). `mp2-patches/lights_out.c` puts his light
140 over his feet instead, after the game has placed all four; the others' stay the game's. At that height the light
does not reach his feet near the camera, as he and the bulb together are taller than it is.

A test is the survey with MP2's minigame 0x16 in a 1 vs 3 one's place (event `0x4D500216`), and
`COMBINED_CHARACTERS=0613` for Waluigi beside Luigi with bulbs.

### MP1's motions on MP3's models: the joints are numbered the other way round

A motion (MTNX: u16 track count at +8, frame count at +0xA, key frames at the offset at +0x10, key values at +0x14,
track offsets from +0x18; a track is 16 bytes, its joint the byte at +9 after 0x80) names its joint by number, and
joint N is the Nth group object (`..._group`, type 0x3D) in its model's OBJ1 in file order. MP1's models list the
skeleton depth first, children in order; MP3's (MP2's) list it depth first with the children reversed, high and low
models alike. So an MP1 Luigi motion on MP3's Waluigi, or an MP1 Peach motion on MP3's Daisy, would drive the wrong
joints: in MP1's Chance Time Waluigi's head took his right hand's -40 degree pitch and he folded into a ball. Every one
of Luigi's 158 MP1 motions (his dir's files 0-0x9D, all stored uncompressed) has the same 13 joints in the same order,
and Peach's the same 16.

`mp1_guest_dirs::remap_motions` rewrites the joint of every track of every motion in a guest's copied dir as it is
made, by the guest's `joints` (MP1 joint -> MP3 joint). Luigi's (MP1's order: root, head, l. leg, shin, foot, r. leg,
shin, foot, l. arm, hand, item hook, r. arm, hand): `0 12 9 10 11 6 7 8 3 4 5 1 2`. Peach's 16 (MP1 order: root,
bmerge10, cone7_2, cone7_3, bmerge13, bmerge14, item_hook, bmerge15, bmerge16, cyl1_1, cyl1_5, octa2_1, cyl1_2_1, cyl2,
octa3_1, skirt; MP3's: root, skirt, cyl1_2_1, cyl2, octa3_1, cyl1_1, cyl1_5, octa2_1, bmerge15, bmerge16, bmerge13,
bmerge14, item_hook, bmerge10, cone7_2, cone7_3): `0 13 14 15 10 11 12 8 9 5 6 7 2 3 4 1`. MP3's Waluigi keeps
Luigi's joint names, so the two lists can be read side by side. Stderr's "Waluigi's dirs ... 158 motions on MP3's
joints" says it ran. Other MP1 dirs hold a few motions of 13 or 16 joints (dirs 9 and 10), left as they are; dir 48
(0x30) is Bobsled Run's, below.

### A hook's mesh and its joint

Coin Block Bash (overlay 0x15) and Piranha's Pursuit tell where the hammer in a player's hand is from a table made as
the scene starts: `func_8002040C(model, step, "item_hook")` plays the swing's motion through and keeps the hook's
matrix for each step-th frame. It finds the hook by name among the model's meshes, then hands the mesh's number on as a
joint's. In MP1's own characters' models the hook's joint has its mesh's number (Peach 6, Luigi 10). In MP3's models it
doesn't: Daisy's hook is mesh 6 on joint 12, Waluigi's mesh 10 on joint 5, and their joints 6 and 10 are a shin. So the
hammer was drawn in their hand but hit where the shin was, behind them, and never reached a brick (issue #359).

`mp1-patches/hook.c` looks up the joint that holds the hook's mesh. For MP1's own characters that is the same number as
before. The hammer as it is drawn goes by the mesh and was right all along.

### MP1's motions on a slot: as long as the slot's character's own

MP1's scenes give some motions a length by the character's dir (the character table's dir number, the stand-in's for a
guest), each the length of that dir's own motion. Chance Time (overlay 0x01, func_800F78C4 and func_800F7E08) plays
the cheer 0x39 for 70 frames for dirs 1 and 6 (Mario, Peach) and 60 for the rest, 0x3D and 0x3F for 70 and 80 for
Mario and 60 for the rest. The motion player (func_80017DB0) hands that length to func_80025FF0, the model's end frame
(model +0x5C, then +0x50), and the motion stops there; Chance Time's last state (func_800FB00C) then waits until both
players' frames (func_80025D18, model +0x48) reach their motions' own frame counts (func_80025D40, the count at +2 of
the motion's row). Peach's cheer on Daisy is 70 frames, so in Yoshi's slot (dir 3, 60) it stopped at frame 60 with her
arms in her body, the wait never ended, and the game hung (issue #30).

So `mp1_guest_dirs::fit_motions` gives each slot's table, for each of Chance Time's three (`TIMED_MOTIONS`) of the
guest's longer than the slot's character's own, a copy retimed to that length. Luigi's three are 60 frames as are the
slots' but Mario's (70, 70, 80), so only Peach's cheer, 0x39, 70 frames, is retimed for Daisy, to 60 in the slots of
Luigi, Yoshi, Wario and DK. The retime is: every key's time scaled by (to - 1) / (from - 1), each track's first frame and length with it, and a
Hermite key's two slopes (they are a frame's) by the inverse, so the motion plays whole in the stand-in's frames. A
key's time is a signed halfword from the file's +0x10, a value a float from +0x14; a track's interpolation (+2) is
Hermite (0x23CD: value and two slopes a key, one float with a single key) or linear (0x4954: the value). One whose keys
don't fit (two would fall on one frame, rounding half away from zero) only has its frame count cut to the stand-in's,
so it stops short but ends. A guest's motion shorter than the stand-in's is left as it is: the wait reads its own,
shorter, count.

Only those three: from v0.1.10 every one of the guest's motions longer than the slot's own was retimed (106 of Luigi's
on some slot), and a motion retimed plays faster, as the scenes loop or end it by its own count. Luigi's idle, 0, is
79 frames: in Yoshi's slot (40) its keys don't fit, so it was cut to 40 and Waluigi looped half a breath, and in Peach's
(69) it was retimed, 1.14 times as fast, in MP1's minigames (Ground Pound) and board scenes alike (issue #89). Every other motion of a guest's plays at its own pace. Stderr's "... motions on MP3's joints, N retimed to a slot's length and M cut to it"
says it ran.

### Bobsled Run's riders

MP1's Bobsled Run (minigame 0x1D) reads per-character files from its own dir 0x30 by the player's character, which a
guest's stand-in keeps, so the guest dirs above don't reach them:

- `0xC + slot`: the rider in the sled, a model of its own with only the joints its motions name. Luigi's (0xD) is 4
  groups: root, head, right arm, right hand, MP1 Luigi's joints 0, 1, 11, 12. Peach's (0xE) is 5: root, head (bmerge10),
  hair (cone7_2), right arm and hand (bmerge15, bmerge16), MP1 Peach's 0, 1, 2, 7, 8.
- `0x12 + 5 * slot + k`: its motions. k = 0 and 4 are the rider's, on its own joints (they carry the root's place and
  turn); k = 1-3 are the push and the jump on the player's own model, on MP1's full 13 or 16 joints.
- `0x30 + slot`: the heads on the progress bar, 16x16 at 4 bits a pixel, facing right.

So Waluigi in Luigi's slot rode as Luigi, Daisy in Yoshi's slot as Yoshi (and the finish showed the stand-in again),
and both pushed the sled folded by another skeleton's motions (issue #99). The stand-ins' heads were on the bar (#332).

`mp1_guest_dirs::append_bobsled` makes theirs as the ROM is loaded, for each slot a guest has a dir for: the rider is
their MP3 low model with the base scale of each group under the root that is none of the rider's joints set to 0
(Waluigi's legs and left arm; Daisy's legs, left arm and skirt), so it and all under it draws nothing; the source's
(Luigi's or Peach's) five motions get MP3's joints, the rider's through its own list (Waluigi `0 12 1 2`, Daisy
`0 13 14 8 9`: the rider's MP1 joints through `joints`), the others through `joints`; and each, as `fit_motions` does,
is retimed (or cut) to the slot's own where that is shorter. `append_bobsled_head` makes their head: MP3's (0x21 0x06
and 0x07, as on MP2's bar) in the header of MP1's Peach's. While Bobsled Run plays, `dress_bobsled` points dir 0x30's
table (in the ROM, and the kept dir's table in RAM if 0x30 is the kept dir) at theirs for the stand-in's slot, and
`undress` puts the entries back. Stderr's "Waluigi's Bobsled Run rider at ROM ..." and "MP1's character 1 rides
Bobsled Run as Waluigi" say it ran.

### Mario Bandstand's faces

MP1's Mario Bandstand (minigame 0x26, its overlay at ROM 0x1CCCF0, 0x800F65E0) shows a face by each of the three rows
of the staff, and the conductor's in the box of notes: 16x16 pictures of 8 bits a pixel, by a table of files by
character at 0x800FD128 (dir 0x3A's 0x1B-0x20, Mario's to DK's; no other file of MP1's is one of them). So the
stand-in's showed: Luigi's for Waluigi, Mario's for Daisy (#372). Theirs are MP3's small heads as they are, 18x18
(dir 0x21's 0x0E and 0x0F), which Toad Bandstand gives them too (MP2's own character files, above). `append_staff_faces`
puts them after MP1's ROM as it is loaded, and while Mario Bandstand plays `dress_staff_face` points dir 0x3A's entry
for the stand-in at theirs, as `dress_doll` does; `undress` puts it back. Stderr's "MP1's character 1's Mario Bandstand
face is Waluigi's" says it ran.

### Mario Bandstand's and Toad Bandstand's sticks and violin

What an instrument is held by goes by the player's group: 0 conducts, 1 drums, 2 has the violin, 3 the horn
(func_800F97D0, and the rules page too). The baton, the right drumstick (dir 0x3A's 0x07), the bow (0x0A) and the horn
(0x05) hang on the model's hook, so they are in anyone's hand. The left drumstick and the violin hang on nothing: they
move by motions of their own, made for where Mario's left hand is (0x09 beside the character's motions 0x8C and 0x8B,
0x08 beside 0x91, and the one in the violin's model, 0x04, beside 0x89 and 0x88). With the new characters the stick hung
in the air by a Toad's head, or was behind the drum with Waluigi, and the violin was over the face, inside Baby Bowser's
head or in Daisy's dress (#1134). Each body has its own (`extra_guests::in_left_hand`, and `in_guests_left_hand` for
Daisy and Waluigi): the stick where the hook is in the right hand, mirrored; the violin as far from the hand as from
Mario's, and four fifths as big for the Toads and Belltop. The violin stands at its model's resting place until the
first note, so that is moved too. `dress_held` points the files' entries at them for the player who has that group. MP1
deals the groups of a 4-player minigame by chance as its rules start (func_800F9E64), whatever they were as it was sent
there, so `mp1-patches/groups.c` calls for it just after (`combined_groups_dealt`), rules shown or not.

The Toads' and Belltop's hands were behind the drum as well. The drum can't be made smaller for them, as the Toads that
play along have copies of the player's, so they hold their arms further out and up in those three motions
(`mp3::Build`'s `out` and `up`), as those Toads do. The sticks turn with them. A Toad's arm is one short joint, which
doesn't reach past the drum however it turns: his shoulders are moved out too, where the drum hides the gap.

MP2's Toad Bandstand (minigame 0x1A, overlay 0x18) is made the same, without a violin: the left stick is dir 0x28's files
8 to 10, each a model with its movement in it, beside the drummer's motions 0xA6 to 0xA8. Two of the four players drum
and load the same three files, so no entry can be right for both: `mp2-patches/toad_bandstand.c` has each player's own
(`toad_bandstand` in `src/combined.cpp`) put in the dir just before that player is loaded.

A test: `COMBINED_MP1=2,COMBINED_MP2=0,COMBINED_MP1_MINIGAME=0x26` and `COMBINED_EXTRAS`, or the survey with the event
`0x4D500126`; who has what is dealt anew each time. `0x4D50021A` is MP2's, which goes by the sides. Stderr's
"MP1's Mario Bandstand's file 0x9 is in Belltop's hand" says MP1's ran.

### Crane Game's dolls

MP1's Crane Game (minigame 0x23) puts a doll of each other player in the machine: dir 0x36's file `2 + character`
(its overlay's table at 0x800FFC00, 8 bytes a row, by the character; 8-0xA are the prizes that are no one's). A doll is
a plush of MP1's own textures, not MP3's layouts: Luigi's (3) `lu_DEF` (overalls and shirt, the very texture of his
low model's) and `ng01_DEF` (face and cap, the cap's L at 10, 7 in a white disc); Peach's (4) `ng03_DEF` (face and
hair), `peach_2_DEF` (dress) and `peach_3_DEF` (crown, earrings, dress, and the yellow of her hair's back). So a guest's stand-in's doll was in the
machine while the HUD named the guest (#221).

`mp1_guest_dirs::append_dolls` makes theirs as the ROM is loaded (`guest_files::made`): Waluigi's is Luigi's with
the shirt and cap violet, the overalls near black and the L turned upside down (a Γ: 10x10 at 10, 7 of texture 1);
Daisy's is Peach's with her yellow hair auburn (the face's and the back's in `peach_3_DEF`, 55 degrees, beside the
crown's paler yellow at 61, which becomes the red of Daisy's own crown, its red gem gold: the back was left blonde
until #221, the crown Peach's until #445), her dress's pinks orange and the blues turquoise. MP1 keeps
one texture of a name, as MP2 does (`lu_DEF` is the low model's too), so theirs are named their own (W, D). While
Crane Game plays, `dress_doll` points dir 0x36's entry for the stand-in at theirs, as `dress_bobsled` does, and
`undress` puts it back. Stderr's "Waluigi's Crane Game doll at ROM ..." and "MP1's character 1's Crane Game doll is
Waluigi's" say it ran. A test: `COMBINED_CHARACTERS=3761` and the survey with the event `0x4D500123` in a 1 vs 3
minigame's place (MP3's 0x01) and its groups `0x00010101`; MP1's 0x800F09F4 is 0x23 while it plays.

MP2's Crane Game (ID 0x11, overlay 0x10) has the same dolls: its dir 0x20's files 2-7 are dir 0x36's byte for byte,
so its set (`Crane Game (dolls)`, MP2's own character files above) makes them from the same hues and flips
(`guest_files::WALUIGI_DOLL_HUES` and the others, shared by the two). Until #273 it had none, and the stand-in's doll
was in the machine. Stderr's "MP2's Mario's file 0x200002 is Daisy's (Crane Game (dolls))" (the stand-in's file) says it ran; the test is MP1's
with the event `0x4D500211`, MP2's 0x800FA63C 0x10 while it plays.

### Shy Guy Says' flags

MP1's Shy Guy Says (minigame 0x28) draws each player's red and white flags from dir 0x3C, `0x0B + character` and
`0x11 + character`, hung on their hands by two mesh numbers a character in its overlay's table (ROM 0x1E0778, at
0x800FD6C8: 9 and 12 for Mario and Luigi, 5 and 8 for Peach). A guest's model numbers its meshes as its source's
(Luigi's, Peach's), so with the stand-in's numbers the flags hung from the wrong parts of the body, or were not drawn
(#223). While it plays, `dress_flags` points the stand-in's two flag entries at the source's and puts the source's
row in the table (the ROM's bytes, kept and put back at `undress`). Daisy holds Peach's flag hands, whose white gloves
are hers. Luigi's have his green shirt for cuffs (`lu_DEF`, the files' one texture), so Waluigi's are made as the ROM
is loaded (`append_flags`): Luigi's with his doll's turns of `lu_DEF` (green to violet, blue near black) and the
texture named his own. Stderr's "MP1: Waluigi's Shy Guy Says flag hands at ROM ..." says they were made, and "MP1's
character 0 holds Shy Guy Says' flags as Waluigi" that a minigame used them. A test: `COMBINED_MP1=2,COMBINED_MP2=0,COMBINED_MP1_MINIGAME=0x28` and
`COMBINED_CHARACTERS=6767`, the 4-player pokes.

Its rules page (overlay 0x6F, ROM 0x2DB2A0, at 0x800F65E0) shows the players with their flags by a copy of that table of
its own, at ROM 0x2F3B08. `hold_flags` writes a row in both, for a guest and for an extra; before, only the minigame's
was written, and their hands were empty while the rules were read (#758). Both pages' test, with a guest and
two extras: `COMBINED_CHARACTERS=2071,COMBINED_EXTRAS=-5-2` (Peach, Belltop, Daisy, a Baby Bowser).

An extra holds Luigi's flag hands, in this one and in MP2's (0x36, dir 0x41's files 4-7). His hang from the wrist, down
along y, and an extra's hands lie out to the side (`hands_out`, `src/retarget.h`), with their arms' movements turned for
that. So the flag hands are turned a quarter as well, each to its own side (`lay_out_hand`): before, the flags lay flat
against the extras' bodies, in play and on the rules pages (#1134). Tests: `COMBINED_CHARACTERS=0164,COMBINED_EXTRAS=0125`
(Toad, Battle T, a Baby Bowser, Belltop), the survey's event `0x4D500128` (MP1's) or `0x4D500236` (MP2's) for MP3's 0x19.

### Bowser's cannon

A party on Wario's Battle Canyon ends (the Superstar scene, overlay 0x41, ROM 0x25FC70) with Bowser firing the player in
fourth place out of his cannon. `func_8010102C` puts them in its mouth by two tables by the player's character: a place
(ROM 0x2788E4, at 0x8010F254, three floats each) and a turn (ROM 0x27892C, at 0x8010F29C, degrees), each made for that
character's model. By the slot's, Waluigi in Mario's hung over the mouth's corner and Daisy there showed only her hat
(#580). `dress_cannon` writes the guests' own (`CANNON_GUESTS`: Peach's for Daisy, and for Waluigi Luigi's moved 13 left
and 20 down, as he is taller and his feet kick through the barrel's back any higher) in the stand-in's rows as the
party's end starts, put back at `undress`. Stderr's "MP1's character 0 has MP3's character 6's place in Bowser's cannon"
says it ran. A test: `COMBINED_BOARD=mp1-warios-battle-canyon`, the guest as the fourth player, and MP3's overlay sent
to its Results (0x4F).

### Treasure Divers' chests

Treasure Divers (overlay 0x04, ROM 0xEE9A0) puts a chest a diver carries up by a table by the player's character (ROM
0xF67A4, at 0x800FE3E4, three floats each), made for how that one's own movement holds it: over the head in Mario's and
Luigi's raised hands, out in front of Peach. By the slot's, Daisy in Mario's swam up with the chest over her head and her
arms out below it (#1057). `dress_chest` writes the row of the one whose movements the player has in the slot's while the
minigame plays, put back at `undress`: Peach's for Daisy, Luigi's for Waluigi, and Mario's for Party Extras' characters,
also as Wario. Stderr's "MP1's character 0 carries Treasure Divers' chests as character 2" says it ran; nothing is said
where the two rows are the same. A test: `COMBINED_CHARACTERS=7124`, Daisy in Mario's slot.

### Handcar Havoc's heads, Slot Car Derby's cars and Bowl Over's pins

Three more MP1 minigames read a file a character of their own, by the slot. While one plays, its explanation included,
the stand-in's entry is the guest's (`dress_file`, put back at `undress`), as Crane Game's dolls:

| Set | Minigame | What it is | Daisy and Waluigi |
|---|---|---|---|
| 0x43 0x0F-0x14 | Handcar Havoc (0x2F) | the heads on its progress bar, in Mario Bandstand's layout | MP3's 0x21 0x0F and 0x0E, as on Mario Bandstand's staff |
| 0x39 0x00-0x05 | Slot Car Derby (0x25) | each character's car, its body's colour one texture; the head on it is the player's own | made as the ROM is loaded (`append_slot_car`), as MP2's |
| 0x23 0x09-0x0E | Bowl Over (0x11) | the pin a player stands as | made as the ROM is loaded for each slot (`append_pins`): the slot's own pin turned to the guest's colour, as the minigame finds a pin's parts by names that are the slot's |

A test is the survey with the event `0x4D50012F` in a 2 vs 2 minigame's place, `0x4D500125` in a 4-player one's or
`0x4D500111` in a 1 vs 3 one's (its first side alone, so the other three are the pins), and
`COMBINED_CHARACTERS=6712` (`1267` for Bowl Over); MP1's 0x800F09F4 is the minigame's ID while it plays. Stderr names
each file as it is put in.

A car's model has a head of its own, its character's. The race takes the player's from his low model (0x9F) by its name
(`func_80020EA0`, sized by a table of the race's), but MP1's rules screen (0x6F) shows the car as it is, so Peach and
Luigi came up in Daisy's and Waluigi's cars there (#433). `mp1-patches/slot_car.c` puts the player's own on for those two
as the car's run in starts (`func_80105B24_MinigameInstructions`), with the race's sizes; `combined_stand_in` (0x8F000F10)
says who they are. MP2's rules (0x60) join it themselves. A part's current size (0x50 of its place, what the race sets) is
drawn only in a model with an animation. The rules' cars have none and are drawn by matrices made at the load, so there
the size goes in the place's loaded one (0x20) and `func_8003394C` makes the matrices again.

## Story Mode

MP3's Story Mode lets six characters play and has Daisy and Waluigi for rivals: she holds the Beauty Star Stamp on
Backtrack, he the Mischief one on Waluigi's Island. `mp3-patches/story.c` has all eight in the character menu and gives
the two parts away when one of them is the hero:

| You play | Your own chapter's stamp | The rival's part |
|---|---|---|
| one of MP3's six | Luigi's (Mario's when you play Luigi), as MP3 has it | Daisy, Waluigi |
| Daisy | Luigi's, in Peach's chapter | Peach, on Backtrack |
| Waluigi | Luigi's, in Wario's chapter | Wario, on Waluigi's Island |

- **The menu** (`func_80118D48_msetup`) is MP3's with a fourth column: Mario, Luigi, Peach, Daisy over Yoshi, Wario,
  DK, Waluigi. The panel is drawn a column wider out of MP3's own.
- **A scene** is one of the overlays mstory1 to mstory5 and an event (0x800CE20A, `storycall`'s table). A part of theirs
  plays with the stand-in's files, face names, voice and name in the text.
  The openings of Wario's and Peach's own chapters choose their cast by the hero's number, and are told that Wario
  (Peach) plays; in the rivals' scenes only the process of the rival gets the stand-in's files, since the hero is
  the character whose files it asks for.
- **The stamps and the ending.** Here the hero also has motions made for the scene (directory 0x1D: running to the
  stamp, holding the card), from 27 lists by character in mstory1, mstory4 and mstory5. Their last two places hold
  Mario's again, so Daisy's skirt swung off her legs and Waluigi's feet stretched (#825). `hero_lists` gives them
  Peach's and Luigi's (Wario's have 78 tracks for another skeleton: Waluigi came apart in them). Luigi's set the root's
  scale to 1, so `waluigi_size` makes the root's place and scale 1.201 times as big in the file as read, as for the
  guests. The ending's list of the hero's name in gold (0x801120D4 in mstory4) said MARIO the same way: MP3 has both
  names drawn (0x1D files 0x25 and 0x26). The rest of the line starts 3 past the name (0x801120F4). The stamp scenes are
  events 3, 5, 7, 9, 11 and 13, the ending 14.
- **A chapter's players** (`func_80108F74_msetup`): on a Duel board you and the rival, on a party board
  three others, with the rival among them on Waluigi's Island.
- **The results** (`mp3-patches/story_results.c`). A chapter's card takes the character's face and name from lists of
  six with the difficulties behind them, so the two are given theirs there. The save's lists by character
  (0x800D0318, 0x800D0360, 0x800D0366) have six rows and other things of the save's after them: a story finished as
  one of the two shows its rank but writes no row, and the hub's story results stay at MP3's six pages.
- **The ending.** The credits open with fireworks in the shape of the hero's head (`func_80107508_staff`). MP3 has all
  eight heads (directory 0x0B, files 0x3E to 0x45) and lists them at 0x80110540, but takes Mario's for a hero past the
  sixth, so his place in the list is given the two's. The statue a finished story adds to the mountain behind the castle
  is made for the six only (flags 0x21 to 0x26): the two add none.
- **Testing.** From file select, poke the event (0x800CE20A), the chapter and the hero (0x800D0308, 0x800D0309) and
  omovl to 0x75 (`storycall`): it plays that event's scene. A rival's chapter is events 10 to 14.
