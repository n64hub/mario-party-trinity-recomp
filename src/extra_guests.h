#ifndef __EXTRA_GUESTS_H__
#define __EXTRA_GUESTS_H__

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

// Party Extras' characters (Toad, Baby Bowser and Belltop, src/extra_characters.h) for MP1 and MP2: their
// bodies and faces from MP3's ROM, and the movements either game has for Mario made over for them. combined.cpp puts the
// files after each game's ROM as it is loaded (extra_dirs, mp1_extra_dirs). Everything here is a file's data, decoded.
namespace extra_guests {
    using Bytes = std::vector<uint8_t>;
    constexpr int LOOKS = 7;  // mp3_extra::Extra
    constexpr int BODIES = 3; // those of one body in other colours share their movements
    enum class Game { MP1, MP2 };

    // What is needed of MP3's ROM: on MP3's thread, while its ROM is the one in place. The first call does it.
    void take(std::span<const uint8_t> mp3_rom);
    bool taken();

    int body_of(int look);
    const char* name(int look);

    // Movements of Mario's in `game` made over for the body, whose model there `mario` is. One that can't be is empty.
    // `drums`: they are at a drum, which hides the hands of a small one that holds them as he does: it holds them up
    // beside it, as MP1's own Toads do.
    std::vector<Bytes> movements(Game game, const Bytes& mario, const std::vector<Bytes>& motions, int body,
        bool drums = false);

    // `thing`, the movement of something a minigame keeps in Mario's left hand by a movement of its own, hung on no joint,
    // while he moves as `his`, or the model with that movement in it: for the body's own left hand as it moves in his
    // place. Empty if either is not as expected.
    enum class Hold { Drumstick, Violin };
    Bytes in_left_hand(Game game, const Bytes& mario, const Bytes& his, const Bytes& thing, int body, Hold hold);
    // The same for one of MP3's own two, 6 Waluigi or 7 Daisy, whose model there is `model` and who moves as `motion`
    // where he moves as `his`.
    Bytes in_guests_left_hand(Game game, const Bytes& mario, const Bytes& his, const Bytes& thing, int character,
        const Bytes& model, const Bytes& motion, Hold hold);

    // The model, with the names a game finds a part or a texture by: the head's and the body's meshes, and the face's
    // texture. An empty one stays the look's own. Textures' own names say the look: a game keeps one of each name, and
    // two colours of one body have the same in MP3.
    Bytes model(int look, const std::string& head, const std::string& body, const std::string& face);
    // The pictures of the face the games put on that texture: eyes that blink, or a mouth that speaks.
    const Bytes& face(int look, bool speaks);
    // The names of its hands' meshes, as either game has them.
    std::string hand(int look, bool right);
    // Its number among the model's meshes, in their order; -1 none.
    int hand_number(int look, bool right);

    // The look's body with the movement a model of Mario's has in it (its MTN1 chunks, one a joint), made over for it.
    // `standing` is the model he has in `game` with the same joints. Empty if either is not as expected.
    Bytes moving_model(Game game, const Bytes& standing, const Bytes& moving, int look);

    // model(), with a movement of its own to stand in, as every character's in either game has: a scene that asks for no
    // movement plays that one. Belltop's in MP3 has none, so his is the one Mario's model (`mario`) has, made over.
    Bytes standing_model(Game game, const Bytes& mario, int look, const std::string& head, const std::string& body,
        const std::string& face);

    // The look in the place of Mario in a piece a minigame has of him, `his` (a rider, a driver): its model posed as he
    // is, and the movements the minigame has for him made over. `seated`: he is at a place in something, which hides his
    // legs and what else of him there is no model of. So it is where he is, moved by `lift`, and has no more of it than he
    // has. Else it stands as high as he does. Its head is `head` times as big as it is on it. Empty if the model is not as expected.
    struct Piece {
        Bytes model;
        std::vector<Bytes> motions;
    };
    Piece piece(const Bytes& his, const std::vector<Bytes>& motions, int look, bool seated, const std::array<float, 3>& lift,
        float head = 1);
    // The look as a doll that sits, as big as Mario's in Crane Game, `his`.
    Bytes doll(const Bytes& his, int look);

    // MP3's pictures of its head: 18x18, or for `tiny` 16x16; and its box on the status panel, 98x38, the head in it.
    const Bytes& head(int look, bool tiny);
    const Bytes& box(int look);
    // Three frames of its face, one above the other, in the layout of MP2's strips of them: the ones `frames` says.
    Bytes face_strip(int look, bool speaks, const int (&frames)[3]);
    // Its head, 32x32, in a few colours (RGBA5551): each pixel's number there, 0 where there is nothing.
    struct Icon {
        std::vector<uint16_t> colours;
        std::vector<uint8_t> pixels;
    };
    const Icon& icon(int look);
}

#endif
