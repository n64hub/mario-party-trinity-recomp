# Party items

Items this program adds beside the games' own, made by nreezs. They are for a party, on the boards of all three games.
Each has a row under **Items** on the Party Options page (`docs/menus.md`), off at first and marked Experimental. With
all of them off, items, shops and choices are as they were.

| Item | What it does | Rarity | Price | How often a COM player that can use it does, ahead / behind |
|---|---|---|---|---|
| Dash Mushroom | Adds 5 spaces to this turn's roll | Common | 10 | 50% / 50% |
| Warp Pipe | Takes its player to the space of another, drawn at random | Common | 10 | 25% / 45% |
| Gold Flower | Three numbers of 1 to 10 are drawn, and it gives as many coins as they make | Uncommon | 15 | 60% / 60% |
| Super Warp Block | Its player trades places with one they pick | Rare | 25 | 15% / 50% |
| Custom Dice Block | Its player picks this turn's roll, 1 to 10 | Rare | 25 | 30% / 50% |

Ahead is 1st and 2nd place, behind 3rd and 4th.

## Where they are found

- **An Item space, when Toad has it.** What he offers is drawn from his own eight and these: a common one is as likely as
  one of his, an uncommon one half as likely. A rare one is among his rare items, as likely as each of those.
- **Toad's shop**, on a board with MP3's shops. Its list is the first three of what it would sell, then two of these.
  Baby Bowser's shop and his Item spaces, the Item minigames, the hidden blocks and Bowser Land's own shop are as they
  were.

An MP1 board whose items are off (`docs/boards.md`, An MP1 board without items) has none of these either, and the five
rows are locked with Item Shop's.

A party keeps the ones it began with (`OWN_PARTY_ITEMS` on MP3's boards, `GUEST_OPTIONS` on MP1's and MP2's, in
`mp3-patches/boards.c`), so turning one off later changes the next party, not a saved one. One already held still works.
One this version doesn't have, in a party saved by another, is gone from its player's hand when the party goes on, and
nothing else is.

## With MP1's blocks

The Dash Mushroom and the Custom Dice Block set the turn's roll, so the block rolled with one of them in use is always a
plain one, never MP1's Plus, Minus, Speed, Slow or Warp block (`combined_die_plain`).

## Online

A match has its host's rows, for every player, as the rest of the page (`src/party_options.cpp`). What an item keeps
from its use to the roll is part of the match's own state (`NETPLAY_STATE`).

## Adding one

1. Its number, at the end of the list in `mp3-patches/party_items.h`: a saved party holds these numbers, so none moves.
2. Its picture in `tools/item_icons.py`, drawn from plain shapes, and the tool run again. The small one is given to MP1's
   and MP2's status panels too, by `take_item_panels` in `src/combined.cpp`.
3. Its entry in `items` in `mp3-patches/party_items.c`, with its words, its rarity and what it does.
4. Its row in `mp3-patches/party_options.c` and its bit in `src/party_options.h` and `src/boards.cpp`, in the same order.
   The page's Items tab is full with these five and the Bowser Bomb, and the bits are (`combined_mp1_options`,
   `GUEST_OPTIONS`), so a sixth needs room made in both.
5. Its row in the table above.
