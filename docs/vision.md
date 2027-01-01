# Vision

What Mario Party Trinity: Recompiled should be, and how to choose when a question about it has no answer yet.
`docs/decisions.md` has the concrete decisions, by number. Where a decision there differs from a line here, the decision
holds, with its reason. A new thought about where the game is going goes here; what it means for one screen, board or
minigame goes there.

Neither page is written in stone. The game is alive and grows, and a decision can be made over when there is a better
one, with care for what players already have (Playing alone, and progress).

The page is shared by those who steer the game, and a pull request is how it changes. What they haven't settled, or may
see differently, is at the end (To be settled).

## One game

- It feels like one game, never three in a box: no loading, no change of window, sound or controls that gives a switch
  away (4).
- The three games are respected, and tweaked where that makes sense. A board or minigame plays as in its own game, and a
  tweak has its reason written down (22).
- It looks like Mario Party 3 because that was the practical way to start. Over time it should look no more like 3 than
  like 1 or 2: about halfway a mix of the three, halfway its own (92). "Mario Party 3 has it so" is no reason of its own
  for how a new or changed screen looks. A screen changes when it is worked on, and the game never looks like two at once.
- Its own half is authentically Mario: closer to the Nintendo 64's Mario than to the newer games', though a mix is fine,
  and with no themes from the real world. New designs are made of what the games have, such as Fire Flowers and Stars
  ([#583](https://github.com/n64hub/mario-party-trinity-recomp/issues/583)).
- The same everywhere: what is decided for one minigame, board or screen holds for every one of its kind, in all three
  games. An exception has its reason in the decisions (53, 71). A fault is fixed in every place that shares its cause.

## Good choices before options

- A good choice made for the players comes before making them choose. Some options are still needed, and wanted (93).
- An option is weighed before it is built, also one that is asked for: how many would use it, and which other options it
  meets, since every pair that can meet has to be tested.
- What a game had is on as that game has it. What adds to or changes how it plays starts off (25, 80). A better picture
  starts on.
- What shapes a party is chosen at the party's setup or bought in the coin bank (37, 76). The settings' tabs are for the
  picture, the sound, the controls, and what only skips a wait (109).
- What is bought is put on and taken off in one place, the castle's computer, so that setting up a party gets no extra
  step (82, 89).
- What fits in a menu the game already has goes there, at least once it is tested, not on a screen of its own: a longer
  party is more choices on the clock where the turns are chosen
  ([#488](https://github.com/n64hub/mario-party-trinity-recomp/issues/488)).
- Options that belong together are kept together, in a group or on a page of their own, such as all that make play
  quicker.
- No two options do the same thing, one that needs another is greyed out while that is off, and a plain fix gets none.

## The picture

- It fills the window, whatever its shape, and nothing is distorted to do it. 3D shows more of the scene, in each view of
  a split screen too. A flat backdrop is tiled, zoomed or mirrored. Bars are only for where every way to fill looks wrong.
  A place still held at 4:3 is unfinished, not meant.
- What belongs at the edge is at the window's edge: panels in the corners, wipes over all of it, and what slides in
  comes from outside. What a wide view shows by accident is hidden by the camera or by more scene, not by bars.
- Motion is smooth at every frame rate, also where the originals moved in steps. A flicker, a jump or a missing piece is
  a fault even on a single frame.
- It may be better than the console's. A flaw that is easy to see is put right even if the original has it, and one you
  have to look for is left. Where the program shows less than the console did, the console is right.
- A button is answered as fast as possible. The goal is one frame, and minigames come first.

## What is in the game

- Rules, timing, events and the characters' own design are the three games' own.
- Every regular board is open from the start, and stays so (38,
  [#484](https://github.com/n64hub/mario-party-trinity-recomp/issues/484)).
  Minigames are earned, or bought early (63, 76). A Mini-Game Stadium, Mario Party 1's or 2's, is to be something to
  unlock in the coin bank.
- New characters, costumes and colours are part of the game, not a list of add-ons: picked, earned or bought where the
  game's own are (82, 88, 89). They are made on the player's PC from the three ROMs (73), so a character from another
  game stays out. Nothing is bundled or downloaded for them. A player can still add packs of their own by hand.
- A new character has a square of its own on the character select, so that Toad and Mario can be in one party. A variant
  of a character is changed with Z on its square, and the hint for it shows only where there is one ([Mario Party
  3's #565](https://github.com/n64hub/mario-party-3-recomp/pull/565)). Story Mode keeps its own characters.
- At one PC each character can wear an outfit of their own, among those already bought, changed with L and R on the
  character select in the same way. The coin bank still sells them, and putting one on there dresses everybody (103). An
  outfit themed on a board is the whole party's or nobody's, changed with Start and seen on the portraits, and so is Off, which leaves
  everybody as they came (105, 113). Every picture of a character shows the colour or board outfit they have on (123).
- A new character is off until it is well tested. After that it is earned, through the coin bank.
- A player never looks like somebody who has a job on the board. The red Toad runs the shop and stands by the Star, so
  the Toads to play as are blue, yellow and Battle T (110). The green Baby Bowser runs the other shop, so those to play as are
  blue, red and purple (125).
- The characters can always be told apart, in the colours each is known by, the same in all three games. Where a costume
  hides who is who, the usual clothes are worn (74, 100).
- What is brought to another game's boards does the same on all of them, and leaves room for what that game has of its
  own (29).
- A picture may tell more than the original's did. A blue space where something happens can show a sign for it, and
  still plays as it did (25, 91).
- What the three games already hold comes before anything made up. Something new to look at is made of it too, and an
  outfit or a model with a shape of its own is for players' own packs (88,
  [#556](https://github.com/n64hub/mario-party-trinity-recomp/issues/556)).

## Playing alone, and progress

- The party came first, and the decisions so far were made for it. What there is to do alone, and something to work
  towards, get more of the attention from here on.
- The two will pull against each other in places. A decision made for the party may then be walked back. It is taken up by
  itself, with what it gives and what it costs, not changed in passing. The boards were, and stay open: what is new is
  earned instead.
- What players have been given is respected. Changing it or taking it away is weighed carefully first.
- The coin bank (76), which clintosfan has thought a lot about, is the foundation to try first: what a player does earns
  coins, and coins open things.

## Online

- Online play is to be a complete experience, not a party with parts missing.
- It is built and on, and called experimental until people have played full parties between their homes. What they find
  comes before anything new for it.
- It has one screen, the same in all the Mario Party recomps, reached from the village or from inside the game.
- An extra can be on in a match when it is sure to be the same for everybody, by the party's setup or the host's setting
  ([#520](https://github.com/n64hub/mario-party-trinity-recomp/issues/520)). One that can't be yet stays out of online
  until it can.
- Each player brings what they have unlocked themselves, kept apart from the others', and what they do in a match counts
  towards their own progress at home. Half of that is there: a match pays into each player's own bank and opens its
  minigames for everyone in it (63, 76). What can be used in a match is still the host's (46, 82, 89, 99).
- So in a match each player wears the costume they chose from their own, if that can be done cleanly. Until it can, each
  character wears what the host chose for them (82, 103).
- The other settings that everybody has to share in a match stay the host's. Costumes in Minigames is the one that should
  be each player's own.

## What gets built

- Stability and fixes come before new content. For now that means new requests wait: the work is on bugs, crashes and
  finishing the Party Extras already under way. A request stays open meanwhile, and waiting is not a no.
- New content is made for Trinity only. The recomps of the three games stay true to the originals, and Trinity is the
  one that is free to go further (138).
- What it costs to build and to test is weighed against how many players it is for.
- Small and finished before large and half done: what is there is polished before more is added. One complete experience
  is better than many loose pieces.
- A large set of additions comes in one feature at a time, off at first, so that each can be looked at, played and
  judged by itself ([#488](https://github.com/n64hub/mario-party-trinity-recomp/issues/488)).
- The Party Extras there are a generous offer from nreezs. What makes play quicker came first, and is in: skipping
  the startup logos, the rules questions and a board's introduction, and a quicker bank, shop and Boo. The new items and
  changed boards are looked at after that.
- The extras that shape a party are chosen on a page of their own at the party's setup, Party Options, and the new
  characters on the character select, with no switch in the settings (116). What has proven itself may stay there or
  move to where it fits best.
- What is new says Experimental until it is well tested (108), not for a set number of releases: several can come out in
  a day. Some things need more testing than others, and some hardly any, such as more turns to choose from. There is also
  more time to test in some weeks than in others.
- The number of things that are Experimental at one time stays small: what is there gets tested, and loses the label as
  soon as it has earned it.
- Boards made with PartyPlanner64 are welcome, though not first in line (8).
- A crash or a freeze doesn't wait for polish.
- A wish waits until somebody asks for it in an issue. For a large addition few would use, a pull request is welcome.

## To be settled

Where this page says too little, where the game is not yet what it says, and where the people who steer the game may
want different things. None of it is a fault: it is what to talk through. To settle one, change the lines above to say
what was agreed and take the point out here, in one pull request. Until then the decisions hold as they are, also where
somebody leans another way, and work that depends on a point asks first. A number in brackets is a decision's.

### Too little said

1. **What there is to do alone.** Today it is Mario Party 3's Story Mode and duels, and a party against computers. What
   comes first is open: Story Mode and duels that pay into the bank, Mario Party 1's Mini-Game Island, Mario Party 2's
   Coaster, a Mini-Game Stadium (Mario Party 1's or 2's), or something of Trinity's own? clintosfan would hold
   the Coaster and Mario Party 2's Stadium until the game is stable and both are tested in Mario Party 2's own recomp, and says Mario Party 1's Island and Stadium are thoroughly tested in its
   own ([#491](https://github.com/n64hub/mario-party-trinity-recomp/issues/491)). Is a mode played as in its own
   game, or rebuilt for all three?
2. **What progress is.** What is earned by playing, what is bought, and is there an end to reach? Stars turn into coins
   and have no use of their own (76).
3. **How long the bank should last.** All it sells but minigames comes to 12,600 coins (82, 88, 89, 99). The prices are
   agreed one by one, but not how many parties it should take to have it all.
4. **Whose progress it is.** The bank and the opened minigames are one for all save files (76), so everyone who plays on
   one PC shares them. amazingalek leans towards one for each save file. Then it has to be said what becomes of the bank
   players have now, so that nobody loses what they earned or bought, and which save file an online match pays into.
5. **What complete means online.** Which modes, boards and options have to work, and what happens when a player drops
   out or wants back in?
6. **What the game's own half looks like** (92). What it is made of is said above (One game), but not
   what a screen made that way looks like. Which one is first?
7. **What the bank sells next.** clintosfan's proposal for the bank
   ([#512](https://github.com/n64hub/mario-party-trinity-recomp/issues/512))
   calls it a foundation for later unlocks. Named since: new characters and their variants ([Mario Party 3's
   #565](https://github.com/n64hub/mario-party-3-recomp/pull/565#issuecomment-8136705283)), a Mini-Game
   Stadium, and perhaps banks with a look of their own
   ([#583](https://github.com/n64hub/mario-party-trinity-recomp/issues/583)). What else belongs there, and at what prices?

### Not yet as this page says

8. **Playing alone earns little.** Story Mode and duels put nothing in the bank (76), and costumes aren't worn there
   (82, 84). A story finished as Daisy or Waluigi isn't kept (75).
9. **More to do alone has waited.** Guest minigames in Mario Party 3's other minigame modes are "low priority, maybe
   after launch" (47), written before this page put more weight there.
10. **Players can't bring their unlocks online.** Room, costume, the characters' colours and special bank are the host's
    (46, 82, 89, 99, 111), and Costumes in Minigames has to be the same for everybody in a match (46).
11. **Much is new at once.** Item shops, Battle Spaces, the bank and the choice of minigames came within days, and need
    whole boards played with them on ([#546](https://github.com/n64hub/mario-party-trinity-recomp/issues/546)). That
    comes before more is added.
12. **The look is still mostly Mario Party 3's** (92).

### Where views may differ

What each has said so far, as far as it is written down. If it is put wrongly here, correct it.

13. **When something gets a setting.** clintosfan has often asked for one
    ([#176](https://github.com/n64hub/mario-party-trinity-recomp/issues/176),
    [#498](https://github.com/n64hub/mario-party-trinity-recomp/issues/498),
    [#500](https://github.com/n64hub/mario-party-trinity-recomp/pull/500)), and has also said when none is needed
    ([#579](https://github.com/n64hub/mario-party-trinity-recomp/issues/579)). To clintosfan, one that skips a wait is
    welcome when it can't slow the game down ([#488](https://github.com/n64hub/mario-party-trinity-recomp/issues/488)).
    amazingalek would first look for one choice that is good for everybody (93). Where is the line?
14. **When something new is well tested.** Who says so, and what does it take? nreezs suggests that it has been played
    online by real people and has no open bugs ([Mario Party 3's
    #568](https://github.com/n64hub/mario-party-3-recomp/pull/568#issuecomment-8160682623)). clintosfan would show a
    character's square only once it is earned ([Mario Party 3's
    #565](https://github.com/n64hub/mario-party-3-recomp/pull/565#issuecomment-8136705283)).
15. **Computers' coins.** All of them go into the bank, like the players' (76), which amazingalek chose. clintosfan would
    pay in all of the players' coins and a smaller share of the computers', so that somebody playing alone isn't at it
    forever, but doesn't empty the shop too fast either. How big a share, and does it hold for computers' Stars and for
    the special banks (99) too?
16. **The careful way, or the whole one.** For the shrill sound of Fast-Forward, clintosfan wanted the simple and safe
    part, a volume of its own, and to hold off on music at its normal speed, so as not to risk the timing or bring lag
    back ([#611](https://github.com/n64hub/mario-party-trinity-recomp/issues/611)). Both were built, and measured (101).
    When somebody who steers the game would hold off, is it held, or may it go in once it is shown to be safe?
17. **drwienerful's view.** drwienerful made [online play for Mario Party
    3](https://github.com/n64hub/mario-party-3-recomp/issues/314), where every PC runs the same game in step. What they
    think of each player wearing their own costume in a match isn't written down, and would help most there.
