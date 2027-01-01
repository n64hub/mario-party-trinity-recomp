// The combined program's: MP2's Chance Time scene (MP2's overlay 0x34), played from an MP3 party: an MP2 board's !
// space's (mp3-patches/boards.c), and Bowser's, with Bowser hosting, as his Bowser space sends it there. And MP2's
// Bowser space scene (its overlay 0x53), an MP2 board's Bowser space's, the same way (guest_scene_play). tools/build.sh adds
// this file to MP3's patches for the combined program only. MP1's own scenes, an MP1 board's Chance Time, Bowser space,
// Boo, the Event Block's Koopa and Bowser, Koopa at the start and Bowser's visits, are played in MP1 the same way
// (combined_mp1_play). So is a guest board's party opening, its own game's (combined_guest_opening).
//
// MP3's screen closes with the guest's own wipe for the scene, src/combined.cpp plays the scene in MP2 as it plays MP2's
// minigames (MP3's players, coins and Stars in, the one who landed as the one on the space), and what it moved comes
// back as each player's change of coins and Stars, given or taken here by MP3's own rules: coins by MBPlayerCoinAdd (0
// to 999, the coin record), Stars 0 to 99. The status boxes read both from GwPlayer each frame.

#include "patches.h"
#include "game/board.h"
#include "game/gamework_data.h"
#include "game/process.h"
#include "game/wipe.h"
#include "overlays/ovl_80_shared_board/105D50.h"
#include "overlays/ovl_80_shared_board/106A50.h"

// The native (src/combined.cpp), at an address of its own past MP3's patches/syms.ld: plays it with player as the one
// on the space, Bowser hosting if bowser, and leaves each player's change of coins, then of Stars, in changes. 0 if MP2
// is not there to play it.
s32 combined_chance_time(s32 player, s16* changes, s32 bowser);
__asm__(".globl combined_chance_time\n combined_chance_time = 0x8F000F0C\n");

// And an MP2 board's Bowser space: MP2's own scene of it (its overlay 0x53), his roulette and his Chance Time after it
// where it lands there, player as the one on the space. 0 if it was not played, else 0x100 with the roulette's outcome
// in the low byte (MP2's: 0 Coins for Bowser, 1 Coin Potluck, 2 Chance Time, 3 Revolution, 4 Appearing Act, 5
// Multiplying Toads), and 0x200 for Bowser at the turn's end (the Appearing Act's). Coins and Stars as Chance Time's.
s32 combined_bowser_space(s32 player, s16* changes);
__asm__(".globl combined_bowser_space\n combined_bowser_space = 0x8F000F60\n");

// And MP1's: its scene overlay (0x01 Chance Time, 0x46 the Bowser space, 0x65 Boo, 0x60 the Event Block's Koopa,
// 0x45 its Bowser, 0x5F Koopa at the start, 0x48, 0x49, 0x4F, 0x53, 0x54, 0x5B, 0x57 and 0x5D Bowser's visits, 0x59 and
// 0x5A Bowser's Magma Mountain's roulettes, 0x5C and 0x5E Eternal Star's happening and star keeper, 0x56 Mario's
// Rainbow Castle's happening, 0x47 DK's Jungle Adventure's Whomp, 0x55 Luigi's Engine Room's door switch, 0x4D and
// 0x4E Yoshi's Tropical Island's Thwomp and happening, 0x4B Peach's Birthday Cake's Flower Lottery, 0x50, 0x51 and
// 0x52 Wario's Battle Canyon's first cannon firing, swap and Fly Guy, 0x3F the Last 5 Turns, last5.c's) played on the party's MP1 board, player as the one
// on the space, turns the party's (current turn << 8 | its turns) with the times the start was passed << 16 (what
// Koopa's scene counts; a roulette fork's index for 0x5A; for 0x56 and 0x57, 1 where Bowser is at the castle's top
// before it, and for 0x57 1 << 1 to ask again after its map; for
// 0x47, the Whomp's index | its place << 4; for 0x55, the switch | the doors' count << 1 | the Star's place << 4 | the
// steps left << 8; for 0x4D, the Thwomp's index | its tolls << 1 and << 7; for 0x4E, Toad's island; for 0x4B, the
// lottery as boards.c's PEACH_LOTTERY keeps it; for 0x50, the cannon | the targets << 2; for 0x51, the cannons' targets
// before it; for 0x52, the targets | the Star's place << 1 | the steps left (7 at most) << 5 | who is on path 3 << 8 |
// 1 << 12 to ask from its second menu; for 0x65, 0, or the window to ask again from after its map).
// The Event Block's three (0x60, 0x65, 0x45) are played on any party's board. 0 if it was not played (MP1 not there, or
// not an MP1 board), else 0x100,
// with 0x200 if the Bowser space went on to Bowser's Chance Time, 0x400 with MP1's minigame number in the low byte if
// to his minigame, 0x800 if a roulette was won or the Whomp or the door switch paid (or the Thwomp, with its toll now in
// the low byte; or the lottery's seed was the winner, with the lottery as it left it in the low byte; or the Fly Guy,
// the low byte 1 to 4 for the player brought + 1, 5 for the ride), and 0x1000 if Toad, the star keeper, the Whomp, the door
// switch, the Thwomp, the Fly Guy or Boo was asked for the map (the menu it was asked from in the low byte: the Fly
// Guy's, 1 or 2; Boo's, 1 his offer, 2 whose coins, 3 whose Star). Coins and Stars as Chance Time's.
s32 combined_mp1_scene(s32 scene, s32 player, s16* changes, s32 turns);
__asm__(".globl combined_mp1_scene\n combined_mp1_scene = 0x8F000F64\n");

// The wipe a guest's board closes with for a scene and opens with after it, as its own game's: a 64x64 mask among that
// game's pictures, drawn by MP3's shape wipe (mp3-patches/boards.c). MP1's wipe type n is its data 0/(43 + n), MP2's
// 0/(20 + n). MP1 picks one per scene (its func_800587EC's last argument) and opens its board again with the type last
// used, the scene's own as it ends; so does MP2. All take 16 frames but the map's, 8.
void guest_wipe(s32 pic, s32 out, s32 frames);
void es_happening_moved(void);
void mrc_scene_over(s32 bowser);
void wbc_bowser_back(void);
void yti_scene_over(s32 scene, s32 played);
void wbc_scene_over(s32 scene, s32 played);
s32 scene_map_closed_take(void);
s32 mp1_star_moves_on(void);
s32 es_last_star(void);
void board_leave_closed(void);
#define MP1_WIPE(type) (0x40000000 | (43 + (type))) // read from MP1 on any board (boards.c's MP1_WIPE_PIC)
#define MP2_WIPE(type) (20 + (type))
#define WIPE_FRAMES 16
#define MP1_MAP_WIPE 6
#define WIPE_MAP_FRAMES 8
#define MP1_SCENE_MAP 0x1000 // combined_mp1_scene's: the scene was left for the map
#define MP1_SCENE_SONG 0x4000 // combined_mp1_scene's: the scene played a song of its own (Bowser's, Toad's fanfare)
#define SONG_STOP_FRAMES 3 // frames MP3's sound is given to play the board's song's stop before MP2 holds it

// The board's song (MB1_Create's), MP3's stop of the song playing (HuAudSeqPlay does nothing for the song it has
// already), and the trace's line (mp3-patches/boards.c).
#include "game/audio.h"
extern s16 D_800CE198_main;
void func_8004A950_main(void);
void combined_board_trace(s32 what, s32 a, s32 b, s32 c);
#define MP1_HAPPENING_ES 0x15C // Eternal Star's happening: everyone is moved at its end
#define MP1_HAPPENING_MARIO 0x156 // Mario's Rainbow Castle's: Toad and Bowser trade places at the castle's top
#define MP1_BOWSER_WARIO 0x153 // Wario's Battle Canyon's Bowser's visit: it ends with the player shot from his cannon
#define MP1_TOP_MARIO 0x157 // Mario's Rainbow Castle's top: Toad's Star or Bowser's visit, the top turning round after
#define MP1_THWOMP_YOSHI 0x14D // Yoshi's Tropical Island's Thwomp: paid, the Thwomp is up as the board opens again
#define MP1_HAPPENING_YOSHI 0x14E // and its happening: Toad and Bowser have traded islands as it opens again
#define MP1_CANNON_WARIO 0x150 // Wario's Battle Canyon's first cannon firing: the player is in the barrel as it opens
#define MP1_SWAP_WARIO 0x151 // its happening: the cannons have turned
#define MP1_FLY_GUY_WARIO 0x152 // its Fly Guy: the player gone with him, or another brought
#define MP1_STAR_TOAD 0x144 // Toad's Star, on the boards with a Toad
#define MP1_STAR_ES 0x15E // Eternal Star's star keeper's
#define MP1_CASTLE_BOWSER 0x800 // combined_mp1_scene's: either of those two left Bowser at the castle's top

// The type of both games' wipes for a scene (guest_scene_play's numbers), out to it or back from it.
static s32 scene_wipe_type(s32 scene, s32 out, s32 bowser) {
    switch (scene) {
        case 0: // MP2's Chance Time, or Bowser's
            return bowser ? 3 : 5;
        case 0x101: // MP1's Chance Time
            return 5;
        case 0x160: // Koopa on the Event Block
        case 0x15F: // Koopa at the start
        case 0x165: // Boo
        case 0x159: // Bowser's Magma Mountain's roulettes
        case 0x15A:
        case 0x147: // DK's Jungle Adventure's Whomp (its board's func_800587EC(0x47, 0, 1))
        case 0x14B: // Peach's Birthday Cake's Flower Lottery (its board's func_800587EC(0x4B, 0, 1))
        case 0x155: // Luigi's Engine Room's door switch (its board's func_800587EC(0x55, 0, 1))
        case MP1_THWOMP_YOSHI: // Yoshi's Tropical Island's Thwomp (func_800587EC(0x4D, 0, 1))
        case MP1_CANNON_WARIO: // Wario's Battle Canyon's first firing and Fly Guy (func_800587EC(0x50, 0, 1), (0x52, 0, 1))
        case MP1_FLY_GUY_WARIO:
            return 1;
        case MP1_HAPPENING_YOSHI: // its happening, the question mark both ways (func_800587EC(0x4E, 0, 4))
        case MP1_SWAP_WARIO: // and Wario's swap (func_800587EC(0x51, 0, 4))
            return 4;
        case MP1_STAR_ES: // Eternal Star's star keeper, and every other MP1 board's Toad: the star both ways
        case MP1_STAR_TOAD:
            return 2;
        case MP1_HAPPENING_ES:
            return 4;
        case MP1_HAPPENING_MARIO: // out on the question mark (its board's 800F740C); back on Bowser's face where the
            return out ? 4 : bowser ? 2 : 3; // scene left him at the top (Toad was there: bowser 0), else the star
        case MP1_TOP_MARIO: // Mario's Rainbow Castle's top: out on Bowser's face to his visit, the star to Toad's Star;
            // back as the scene closes, on who its turn left at the top: Bowser's face after Toad's, the star after his
            // (bit 1 of bowser: asked again after the map, MrcTop).
            return out ? (bowser & 1 ? 3 : 2) : (bowser & 1 ? 2 : 3);
        case 0x14A: // Peach's Birthday Cake's planting and its plant's robbing: a ? space's out, the circle back
        case 0x14C:
            return out ? 4 : 1;
        default: // Bowser's face: MP2's Bowser space (1), and MP1's, his Event Block and his visits
            return 3;
    }
}

// That wipe, out to the scene or back from it; back from it, the map's where the scene was left for the map.
static void scene_wipe(s32 scene, s32 out, s32 bowser, s32 map) {
    s32 type = scene_wipe_type(scene, out, bowser);

    if (map) {
        guest_wipe(MP1_WIPE(MP1_MAP_WIPE), out, WIPE_MAP_FRAMES);
    } else {
        guest_wipe(scene & 0x100 ? MP1_WIPE(type) : MP2_WIPE(type), out, WIPE_FRAMES);
    }
}

// MP2's Chance Time (scene 0) or Bowser space (1), or MP1's scene overlay (scene 0x100 | it), for player holder,
// Bowser's Chance Time if bowser (for MP1's, the times the start was passed), from a board process: what the native
// returned, 0 if it was not played, and nothing changed.
static s32 guest_scene_play(s32 scene, s32 holder, s32 bowser) {
    s16 changes[8];
    s32 played;
    s32 i, stars;
    // MP2's scenes play their own song, and the board's starts over after them (below): it fades out with the wipe,
    // as MP3's board fades it leaving for its minigames, and is stopped with the board closed, SONG_STOP_FRAMES before
    // MP2 takes over, so that MP3's sound is held with no song in it. Stopped only once MP3 was back, its first frames
    // played the song where it was held, then cut it off: a pop as the board opened. Stopped just before MP2 took
    // over, MP3's sound hadn't got to the stop when it was held, and the same frames played as it came back.
    s32 song = !(scene & 0x100);
    s32 cur = GwSystem.current_player_index;

    // MP1's walk stands the player still as a space's event asks for a scene, before the board closes (its 8005727C).
    if ((scene & 0x100) && cur < 4) {
        MBPlayerMotionSet(-1, -1, 2);
    }
    // Asked again after its map (scene_map), the map's own wipe has closed the board for it.
    if (!scene_map_closed_take()) {
        if (song) {
            HuAudSeqFadeOut(WIPE_FRAMES);
        }
        scene_wipe(scene, 1, bowser, 0);
    }
    if (song) {
        func_8004A950_main();
        for (i = 0; i < SONG_STOP_FRAMES; i++) {
            HuPrcVSleep();
        }
    }
    if (scene & 0x100) {
        played = combined_mp1_scene(scene & 0xFF, holder, changes,
                                    (bowser << 16) | (GwSystem.current_turn << 8) | GwSystem.total_turns);
    } else {
        played = scene ? combined_bowser_space(holder, changes) : combined_chance_time(holder, changes, bowser);
    }
    if (played) {
        for (i = 0; i < 4; i++) {
            MBPlayerCoinAdd(i, changes[i]);
            stars = GwPlayer[i].star + changes[4 + i];
            GwPlayer[i].star = stars < 0 ? 0 : stars > 99 ? 99 : stars;
            // An item the scene used (a Boo Repellant, src/combined.cpp's play_guest_scene): the box shows an emptied
            // slot's last icon until its icons are made again, as MP3's own board does after each item used.
            MBStatusItemIconSprReinit(i);
        }
    }
    // MP1 makes its board again after a scene, the player facing the camera (its 8004CD84), till the walk goes on.
    if (played && (scene & 0x100) && cur < 4) {
        HuVecCopyXYZ(&GwPlayer[cur].player_obj->rot, 0.0f, 0.0f, 1.0f);
    }
    if (scene == MP1_HAPPENING_ES) {
        es_happening_moved();
    }
    if (played && (scene == MP1_HAPPENING_MARIO || scene == MP1_TOP_MARIO)) {
        mrc_scene_over((played & MP1_CASTLE_BOWSER) != 0);
    }
    if (played && scene == MP1_BOWSER_WARIO) {
        wbc_bowser_back();
    }
    if (played && (scene == MP1_THWOMP_YOSHI || scene == MP1_HAPPENING_YOSHI)) {
        yti_scene_over(scene & 0xFF, played);
    }
    if (played && (scene == MP1_CANNON_WARIO || scene == MP1_SWAP_WARIO || scene == MP1_FLY_GUY_WARIO)) {
        wbc_scene_over(scene & 0xFF, played);
    }
    // A Star given by Toad, the next one elsewhere: the board isn't opened again before it's shown where, as in MP1.
    // So is Eternal Star's seventh, before its Baby Bowsers' show (EsStar).
    if (played && !(played & MP1_SCENE_MAP) && changes[4 + holder] > 0 &&
        ((scene == MP1_STAR_TOAD && mp1_star_moves_on()) || (scene == MP1_STAR_ES && es_last_star()))) {
        func_8004A950_main();
        board_leave_closed();
        return played;
    }
    // MP1's board starts its song over after a scene that played one of its own, as it comes back: MP3's, held where
    // it was under that song (src/combined.cpp's mp3_music), does too, rather than go on from there. So does MP2's
    // after its Chance Time and Bowser space, which always play their own (its board overlay, loaded again, starts
    // the song): MP3's, stopped before MP2 played (above), starts over too, and so it does where MP2 played nothing.
    if (!(scene & 0x100) || (played & MP1_SCENE_SONG)) {
        if (scene & 0x100) {
            func_8004A950_main();
        }
        combined_board_trace(99, D_800CE198_main, HuAudSeqPlay(D_800CE198_main), 3);
    }
    scene_wipe(scene, 0, bowser, (scene & 0x100) && (played & MP1_SCENE_MAP));
    return played;
}

// MP2's Chance Time for player holder, Bowser's if bowser, from a board process. 0 if it was not played, and nothing
// changed.
s32 combined_mp2_chance_time(s32 holder, s32 bowser) {
    return guest_scene_play(0, holder, bowser);
}

// MP2's Bowser space for player, from a board process: combined_bowser_space's value.
s32 combined_mp2_bowser_space(s32 player) {
    return guest_scene_play(1, player, 1);
}

// MP1's scene overlay for player, from a board process on an MP1 board (the Event Block's, on any):
// combined_mp1_scene's value.
s32 combined_mp1_play(s32 overlay, s32 player) {
    return guest_scene_play(0x100 | overlay, player, 0);
}

// An MP2 board's party opening: MP2's own (its overlay 0x55: the land's story, the dice blocks for the turn order),
// played in MP2. 0 if it was not played, else 0x100, with 0x2000 and the turn order in bits 16 + 2n (the MP3 player
// now n-th). Its coins are left for MP3's opening to give: changes are 0.
s32 combined_mp2_opening(s16* changes);
__asm__(".globl combined_mp2_opening\n combined_mp2_opening = 0x8F000F70\n");

// A guest board's party opening, its own game's (game 1 MP2's, 2 MP1's, as GuestBoard's): MP1's overlay 0x62 (the
// board's logo, Koopa's welcome, the dice blocks for the turn order) or MP2's 0x55, from MP3's party opening's process
// (mp3-patches/boards.c) with MP3's screen black, which it leaves black: MP3's players put in the turn order the guest's
// dice picked, GwPlayer's entries swapped as MP3's own opening swaps them. Both games' openings give everyone 10 coins,
// which are not taken over: the caller gives MP3's 10. 0 if it was not played, and nothing changed.
s32 combined_guest_opening(s32 game) {
    s16 changes[8];
    s32 played, i, j, k, w, want;
    s32 at[4]; // MP3's index, before, of the player at each place
    u32* a;
    u32* b;
    u32 t;

    played = game == 2 ? combined_mp1_scene(0x62, 0, changes, (GwSystem.current_turn << 8) | GwSystem.total_turns)
                       : combined_mp2_opening(changes);
    if (!played) {
        return 0;
    }
    if (played & 0x2000) {
        for (i = 0; i < 4; i++) {
            at[i] = i;
        }
        for (j = 0; j < 4; j++) {
            want = (played >> (16 + j * 2)) & 3;
            for (k = j; k < 4 && at[k] != want; k++) {
            }
            if (k == 4 || k == j) {
                continue;
            }
            // Swapped a word at a time: no memcpy here for the compiler to call.
            a = (u32*)&GwPlayer[j];
            b = (u32*)&GwPlayer[k];
            for (w = 0; w < (s32)(sizeof(GwPlayer[0]) / 4); w++) {
                t = a[w];
                a[w] = b[w];
                b[w] = t;
            }
            at[k] = at[j];
            at[j] = want;
        }
    }
    return played;
}

// The same, with the times the start was passed (MP1's boardWork[31], which Koopa's scene reads), or a roulette fork's
// index (boardWork[0], which Bowser's Magma Mountain's roulette reads).
s32 combined_mp1_play_passes(s32 overlay, s32 player, s32 passes) {
    return guest_scene_play(0x100 | overlay, player, passes & 0x7FFF);
}

