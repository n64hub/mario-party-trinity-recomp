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
MP3's Daisy, whom MP3 itself plays with Peach's motions (her dir has three of her own; 0x800A0748 lists the rest from
Peach's). So:

- Daisy plays every guest motion as Peach's own, minigames' included: her model, Peach's dir's motions.
- Waluigi's model has the male skeleton; Luigi's motions should drive it (MP3's Luigi and Waluigi motions match
  track for track where they share one). To be seen in a frame: his proportions are not Luigi's.
- MP3's motion numbers are not the guests' (MP3 160, MP2 209, MP1 158, few in the same place), so MP3's own Waluigi
  motions fit a guest only by a map made by meaning.

## What breaks at character 6 or 7

Everything indexed by character has six rows; a seventh reads the next table or code:

- MP1: the character table, 0x800C4350 (board models), the voice groups of 7 (0x800B89A4, overlays' `base + chr`),
  names `44 + chr` in the message bank (ROM 0xFCB860), UI tables 0x800C42C0, 0x800C431C, 0x800C537C, 0x800C4334,
  and some minigames' own tables (Face Lift 0x800FC77C, Ground Pound 0x800FA084, Handcar Havoc 0x800FF3A0).
- MP2: the character table, 0x800C9A70 (faces and their animations, 0x28 a row), and the minigames below.

So a Daisy or Waluigi player keeps the slot of a guest character no other player has (src/combined.cpp does this
today), and what is read for that slot is made Daisy's or Waluigi's: the slot's dir's models are MP3's, its motions
Peach's or Luigi's, its scale 1.0, its faces, voice and name theirs.

## MP2's names in a minigame

A minigame writes a player's name in text ("LUIGI WON!", "MARIO / LUIGI WON!") from a table in MP2's main data,
0x800CD028: a pointer a character, Mario to DK, to the name in 7 letters centred in spaces (" MARIO ", "  DK   ", ROM
0xD3EDC-0xD3F0C, beside "  ALL  ", "WON", "LOSES"), drawn in the minigames' own letters, every one of which Waluigi's
and Daisy's names use. src/combined.cpp writes "WALUIGI" or " DAISY " over the name of the slot one plays as the
minigame starts, and MP2's own back as it ends.

The message bank's names (ROM 0x1142DD0, messages 0x46 + character and 0x4C + character, read by func_80068CD4_698D4)
are not read in a minigame: there the bank gives the explanation its minigame's name (0x3D9 + its number) and little
else. Its names are the board's and the menus', which the combined program never shows. The explanation writes no
player's name; the results after a minigame are MP3's.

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

Bowser's Chance Time (MP2's overlay 0x34, for the Bowser Bomb) has names of its own in its overlay's data, ROM
0x2672E0 (DK, 4 bytes) to 0x267304 (MARIO, 8 bytes each; VRAM 0x801101E0, pointed at by a table at 0x801100C8). It
copies them with sprintf into the arguments of the messages whose blocks name players (0x801107C8, 0x80110818,
0x80110828), not into its other lines (Bowser's "not enough Coins" names nobody). The overlay is read from the ROM
after the handover, so the same writes give the slot a stand-in plays the stand-in's name there ("WALUIGI" just fits
in 8 bytes): with Waluigi and Daisy in Mario's, Luigi's, Peach's and Yoshi's slots, the table in RDRAM during the scene
reads DK, WARIO, DAISY, WALUIGI, DAISY, WALUIGI. A stand-in never
plays DK's slot, whose 4 bytes are too short: it takes the first of the six nobody has, and four players leave one of
the first five free.

## MP2 minigames with their own character files

Six files a character, or a row of motions a character, of the minigame's own:

- models: Coffin Congestion 0x130005-0x13000A, Day at the Races 0x1B000B-0x1B0010, Bowl Over 0x1E0012-0x1E0017,
  Speed Hockey 0x2D001B-0x2D0020 (the cars), Face Lift (dir 0x31, tables 0x801098C4, 0x80109A0C), Shell Shocked
  0x320005-0x32000A (the tanks) and 0x32000C-0x320011;
- pictures: dir 0x14 (Hammer Slammer, Give Me a Brake, Mallet-Go-Round), dir 0x2A (Move to the Music, Toad
  Bandstand, Handcar Havoc), dir 0x28, dir 0x21, the portraits 0xA010F-0xA0114 (results);
- motion rows: Bob-omb Barrage, the duels (Desert, Pirate), Rules Land, the Minigame Coaster.

The rest use the character table and the character's dir alone. Not yet looked at: Bumper Balloon Cars, Look Away,
Filet Relay, Sky Pilots, Magnet Carta, Crazy Cutters, Driver's Ed, Torpedo Targets.
