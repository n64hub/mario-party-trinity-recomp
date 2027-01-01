// The other seven characters in the colours the coin bank sells (docs/decisions.md, 111), as src/yoshi.cpp does Yoshi:
// every file the three games unpack is handed to combined_character_file by their patches (mp1-patches/character_colours.c and its
// fellows), and what is a character's in it is recoloured where it lies, before the game has seen it. Only colours
// change, never a size, a name or an attribute.
//
// Yoshi is a skin and shoes. These wear clothes, which a colour takes apart: a cap may turn white and the overalls red.
// So each has a list of bands, a span of hues that is a piece of theirs in some places (Band), and a colour is what each
// piece becomes (Look). Where a cap and a shirt are of one colour, the meshes tell them apart in a model, the head's
// from the others', and in a picture where the face is does (character_files.h's `nose` and `chin`).
//
// Models are known by their textures' names, pictures by their contents (character_files.h, for the US releases).
//
// A board outfit (src/costumes.cpp's combined_outfit) is made into the models themselves. The pictures of a character who
// has one on are in its colours too (docs/decisions.md, 123), over their own colour.
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "recomp.h"

#include "bank.h"
#include "character_colours.h"
#include "character_files.h"
#include "costumes.h"
#include "model_meshes.h"
#include "recolour.h"
#include "../lib/mario-party-3-recomp/lib/mario-party-engine/src/same_math.h"
#include "yoshi.h"

namespace {
    using namespace recolour;

    enum Character { MARIO, LUIGI, PEACH, YOSHI, WARIO, DK, WALUIGI, DAISY, NOBODY };

    // The pieces a look colours, by who wears them.
    constexpr int PIECES = 5;
    enum Mans { CAP, SHIRT, OVERALLS, SHOES, EMBLEM };
    enum Ladys { DRESS, TRIM, BROOCH, CROWN, HAIR };
    enum Kongs { FUR, TIE, LETTERS };

    constexpr uint32_t OWN = 0xFFFFFFFF; // the piece as it is
    using Look = std::array<uint32_t, PIECES>;
    constexpr Look LOOKS[8][COMBINED_CHARACTER_COLOURS] = {
        { // Mario: cap, shirt, overalls. The cap's M stays red.
            { 0xF8F8F8, 0xF8F8F8, 0xE81010, OWN, OWN },     // Fire
            { 0x9CDCFF, 0x9CDCFF, 0xE81010, OWN, OWN },     // Ice
            { OWN, 0x1C2C8C, 0xE81010, OWN, OWN },          // Classic
            { 0xF0B818, 0xF0B818, 0xD89810, OWN, OWN },     // Gold
            { 0x2C1840, 0x2A2470, 0x2C1840, OWN, OWN },     // Shadow
        },
        { // Luigi
            { 0xF8F8F8, 0xF8F8F8, 0x10A020, OWN, OWN },     // Fire
            { 0x9CDCFF, 0x9CDCFF, 0x10A020, OWN, OWN },     // Ice
            { OWN, 0x1C2C8C, 0x10A020, OWN, OWN },          // Classic
            { 0x0C4C1C, 0x0C4C1C, 0x202024, 0x18181C, OWN }, // Mr. L
            { 0x78F020, 0x78F020, 0x60E018, OWN, OWN },     // Gooigi
        },
        { // Peach: dress, trim, brooch, crown, hair
            { 0xFAFAFA, 0xE81818, 0xE81010, OWN, OWN },     // Fire
            { 0xA8E0FF, 0xF8FCFF, 0x10D0F0, OWN, OWN },     // Ice
            { 0x38C8C0, 0xE8F0F4, OWN, OWN, 0xF4ECB0 },     // Rosalina
            { 0xF0BC20, 0xFAFAFA, OWN, 0xFFC800, OWN },     // Gold
            { 0x3C1450, 0xC01028, OWN, OWN, OWN },          // Shadow Queen
        },
        {}, // Yoshi's are src/yoshi.cpp's
        { // Wario: cap, shirt, overalls, shoes, the cap's W
            { 0xF8F8F8, 0xF8F8F8, 0xF8D000, OWN, 0x7C10C0 }, // Fire
            { 0xA8E0FF, 0xA8E0FF, OWN, OWN, OWN },          // Ice
            { 0x1C2C7C, OWN, 0x4870A8, OWN, 0xFFD800 },     // Biker
            { 0xF0B818, 0xF0B818, 0xD89810, OWN, OWN },     // Gold
            { 0x242428, 0x242428, 0x981020, OWN, 0xC01828 }, // Vampire
        },
        { // Donkey Kong: fur, tie, its letters
            { 0xF4ECDC, 0xF01010, OWN, OWN, OWN },          // Fire
            { 0xA8DCF8, 0x1C2C9C, OWN, OWN, OWN },          // Ice
            { 0xE8B020, 0xF01010, OWN, OWN, OWN },          // Gold
            { 0x28282C, 0xF01010, OWN, OWN, OWN },          // Black
            { 0x5C2090, 0xF8D800, 0xE01010, OWN, OWN },     // Grape
        },
        { // Waluigi: cap, shirt, overalls, shoes, the cap's Γ
            { 0xF8F8F8, 0xF8F8F8, 0x7020B0, OWN, 0x7020B0 }, // Fire
            { 0xA8E0FF, 0xA8E0FF, 0x281C60, OWN, OWN },     // Ice
            { 0x4C1C90, 0x4C1C90, 0x182458, 0xFFE000, OWN }, // Tennis
            { 0xF0B818, 0xF0B818, 0x281838, OWN, 0x7020B0 }, // Gold
            { 0x202024, 0xA020FF, 0x18181C, OWN, OWN },     // Midnight
        },
        { // Daisy: dress, trim, brooch, crown, hair
            { 0xFAFAFA, 0xFF8010, 0xFF8010, OWN, OWN },     // Fire
            { 0xA8E0FF, OWN, 0x20E0D0, OWN, OWN },          // Ice
            { 0xFFE820, OWN, OWN, OWN, 0xB04818 },          // Classic
            { 0x188840, 0xF0C020, OWN, OWN, OWN },          // Emerald
            { 0x6420A8, 0xF0C020, 0xF8F8F8, OWN, OWN },     // Royal
        },
    };

    // Where a band counts: a texture's texels by the mesh they are on (a lady's arms and hands apart, for her gloves), a
    // face's texture, a model's plain colours, a picture's cap, body and face.
    enum Place : uint16_t {
        HEAD = 1, BODY = 2, HANDS = 4, FACE = 8, HEAD_PLAIN = 16, BODY_PLAIN = 32, HEAD_PICTURE = 64, BODY_PICTURE = 128,
        FACE_PICTURE = 256, TIE_PICTURE = 512,
        CAP_PICTURE = 1024, SHIRT_PICTURE = 2048, LETTER_PICTURE = 4096, // surely the cap, the shirt, a letter's
        SEAM_PICTURE = 8192,                                               // edge on the cap, the shirt's on the overalls
        DRESS_PICTURE = 16384,                                             // surely the dress
        HAIRY = 32768, // a head's texture that her hair is on too, a plain colour in most models
        HEADS = HEAD | HEAD_PLAIN, BODIES = BODY | HANDS | BODY_PLAIN, PICTURES = HEAD_PICTURE | BODY_PICTURE | FACE_PICTURE,
    };
    // A piece of a character by its colours: the hues `from` to `to` (below 0 for a span over red) of at least this
    // saturation and of a brightness in `dark` to `light`, in `places`. `flat` is the colour it has where nothing shades it.
    // One of saturation -1 is a piece of white or black instead, whatever its hue: `flat` says which.
    struct Band { int piece; float from, to, saturation, dark, light; uint32_t flat; uint16_t places; };
    constexpr float WHITE_OR_BLACK = -1;
    constexpr int BANDS = 6;
    using Bands = std::array<Band, BANDS>;
    [[maybe_unused]] constexpr Band NO_BAND = { -1, 0, 0, 0, 0, 0, 0, 0 };
    // Two more after the eight: Waluigi's and Daisy's on the models src/combined.cpp makes of Luigi's and Peach's, whose
    // clothes are those turned to nearly theirs, or cut from their own. And Donkey Kong's in a painted picture on a model,
    // whose fur is of more shades than his model's.
    constexpr int WALUIGI_OF_LUIGI = NOBODY, DAISY_OF_PEACH = NOBODY + 1, DK_PAINTED = NOBODY + 2;
    constexpr Bands WEARS[DK_PAINTED + 1] = {
        { { // Mario
            { CAP, -20, 14, 0.5f, 0, 1, 0xFF0000, HEADS },
            { SHIRT, -34, 14, 0.5f, 0, 1, 0xFF0000, BODIES },
            { OVERALLS, 222, 262, 0.5f, 0, 1, 0x0000FD, BODIES },
            NO_BAND, NO_BAND, NO_BAND } },
        { { // Luigi
            { CAP, 92, 156, 0.4f, 0, 1, 0x008E00, HEADS },
            { SHIRT, 92, 160, 0.4f, 0, 1, 0x008E00, BODIES },
            { OVERALLS, 215, 262, 0.5f, 0, 1, 0x0000FD, BODIES },
            { SHOES, 15, 42, 0.7f, 0, 0.5f, 0x3F1F00, BODY | BODY_PLAIN },
            NO_BAND, NO_BAND } },
        { { // Peach
            { DRESS, 290, 325, 0.2f, 0, 1, 0xFF79DD, BODIES },
            { TRIM, 329, 350, 0.4f, 0, 1, 0xFF0083, BODIES },
            { BROOCH, 215, 252, 0.5f, 0, 1, 0x0705DD, BODY | BODY_PLAIN },
            { HAIR, 42, 58.5f, 0.86f, 0, 1, 0xFDE800, HAIRY }, // deeper than the crown beside it, so before it
            { CROWN, 50, 66, 0.4f, 0, 1, 0xFDFF56, HEAD | HAIRY },
            { HAIR, 42, 66, 0.5f, 0, 1, 0xE5E500, HEAD_PLAIN | FACE } } },
        {},
        { { // Wario
            { CAP, 36, 54, 0.75f, 0, 1, 0xFDBF00, HEADS },
            { SHIRT, 36, 54, 0.75f, 0, 1, 0xFDBF00, BODIES },
            { OVERALLS, 262, 300, 0.5f, 0, 1, 0x7C00BC, BODIES },
            { EMBLEM, 198, 226, 0.8f, 0, 1, 0x0080FD, HEAD },
            NO_BAND, NO_BAND } },
        { { // Donkey Kong. His skin's shades, on his soles, hands and ears, are of the fur's hue and paler, his eyes' sockets darker.
            { FUR, 8, 25, 0.9f, 0.4f, 0.72f, 0x902F00, HEADS | BODIES | FACE },
            { TIE, -10, 6, 0.8f, 0, 1, 0xE60000, BODIES },
            { LETTERS, 46, 66, 0.8f, 0.7f, 1, 0xFDFF00, BODY },
            { FUR, 8, 16, 0.95f, 0.2f, 0.4f, 0x451100, HEAD_PLAIN | BODY_PLAIN }, // MP1's and MP2's low model, darker all over
            NO_BAND, NO_BAND } },
        { { // Waluigi
            { CAP, 246, 285, 0.5f, 0.16f, 1, 0x340080, HEADS },
            { SHIRT, 246, 285, 0.5f, 0.16f, 1, 0x340080, BODIES },
            { OVERALLS, 0, 0, WHITE_OR_BLACK, 0, 0.2f, 0x000000, BODY },
            { SHOES, 4, 22, 0.85f, 0.5f, 1, 0xE63300, BODY | BODY_PLAIN },
            { EMBLEM, 50, 66, 0.8f, 0.5f, 1, 0xFDFF00, HEAD },
            NO_BAND } },
        { { // Daisy
            { DRESS, 40, 58, 0.25f, 0, 1, 0xEFCA11, BODIES },
            { TRIM, 0, 0, WHITE_OR_BLACK, 0.6f, 1, 0xFDFDFD, BODY },
            { BROOCH, 162, 188, 0.5f, 0, 1, 0x1ABFAF, BODY | BODY_PLAIN },
            { HAIR, 12, 34, 0.68f, 0, 1, 0xE37B25, HEAD_PLAIN },
            NO_BAND, NO_BAND } },
        { { // Waluigi, of Luigi's
            { CAP, 252, 285, 0.5f, 0.16f, 1, 0x340080, HEADS },
            { SHIRT, 252, 285, 0.5f, 0.16f, 1, 0x340080, BODIES },
            { OVERALLS, 230, 247, 0.5f, 0, 0.3f, 0x0F0F32, BODIES },
            { OVERALLS, 0, 0, WHITE_OR_BLACK, 0, 0.2f, 0x000000, BODY },
            NO_BAND, NO_BAND } },
        { { // Daisy, of Peach's
            { TRIM, 28, 38, 0.86f, 0, 1, 0xFF8C00, BODIES },
            { DRESS, 28, 58, 0.25f, 0, 1, 0xFFBB66, BODIES },
            { TRIM, 0, 0, WHITE_OR_BLACK, 0.6f, 1, 0xFDFDFD, BODY },
            { BROOCH, 162, 188, 0.5f, 0, 1, 0x1ABFAF, BODY | BODY_PLAIN },
            { HAIR, 12, 38, 0.68f, 0, 1, 0xE37B25, HEAD_PLAIN },
            NO_BAND } },
        { { // Donkey Kong, painted
            { FUR, 8, 25, 0.72f, 0, 1, 0x902F00, HEADS | BODIES },
            { TIE, -10, 6, 0.8f, 0, 1, 0xE60000, BODIES },
            { LETTERS, 46, 66, 0.8f, 0.7f, 1, 0xFDFF00, BODY },
            NO_BAND, NO_BAND, NO_BAND } },
    };
    // The same for the pictures, drawn from finer models under coloured lights: a shade of yellow is orange there, one of
    // pink nearly red. `flat` is what a middling light makes of the piece.
    constexpr Bands DRAWN[DAISY_OF_PEACH + 1] = {
        { { // Mario
            { CAP, -24, 14, 0.6f, 0, 1, 0xF01800, HEAD_PICTURE },
            { SHIRT, -24, 14, 0.6f, 0, 1, 0xF01800, BODY_PICTURE },
            { OVERALLS, 212, 268, 0.5f, 0, 1, 0x1828D8, BODY_PICTURE },
            NO_BAND, NO_BAND, NO_BAND } },
        { { // Luigi
            { CAP, 84, 165, 0.4f, 0, 1, 0x109010, HEAD_PICTURE },
            { SHIRT, 84, 165, 0.4f, 0, 1, 0x109010, BODY_PICTURE },
            { OVERALLS, 212, 268, 0.5f, 0, 1, 0x1828D8, BODY_PICTURE },
            NO_BAND, NO_BAND, NO_BAND } },
        { { // Peach
            { DRESS, 288, 352, 0.22f, 0, 1, 0xF878C8, BODY_PICTURE },
            { BROOCH, 215, 252, 0.5f, 0, 1, 0x101070, BODY_PICTURE },
            { HAIR, 27, 68, 0.72f, 0, 1, 0xF8C800, PICTURES },
            NO_BAND, NO_BAND, NO_BAND } },
        {},
        { { // Wario
            { CAP, 18, 66, 0.86f, 0.5f, 1, 0xF8B800, HEAD_PICTURE },
            { CAP, 48, 70, 0.4f, 0.85f, 1, 0xF8B800, HEAD_PICTURE },
            { SHIRT, 18, 66, 0.86f, 0.5f, 1, 0xF8B800, BODY_PICTURE },
            { SHIRT, 48, 70, 0.4f, 0.85f, 1, 0xF8B800, BODY_PICTURE },
            { OVERALLS, 262, 326, 0.5f, 0, 1, 0x9018B0, BODY_PICTURE },
            { EMBLEM, 200, 250, 0.6f, 0, 1, 0x182880, HEAD_PICTURE } } },
        { { // Donkey Kong
            { FUR, 8, 27, 0.82f, 0, 1, 0xA83800, PICTURES },
            { TIE, -10, 6, 0.8f, 0, 1, 0xE00000, BODY_PICTURE },
            { TIE, -14, 24, 0.8f, 0, 1, 0xFF2800, TIE_PICTURE },
            { LETTERS, 46, 66, 0.7f, 0.7f, 1, 0xFDFF00, BODY_PICTURE | TIE_PICTURE },
            NO_BAND, NO_BAND } },
        { { // Waluigi
            { CAP, 240, 290, 0.45f, 0.12f, 1, 0x5020A0, HEAD_PICTURE },
            { SHIRT, 240, 290, 0.45f, 0.12f, 1, 0x5020A0, BODY_PICTURE },
            { EMBLEM, 46, 70, 0.6f, 0.5f, 1, 0xE8E000, HEAD_PICTURE },
            NO_BAND, NO_BAND, NO_BAND } },
        { { // Daisy
            { DRESS, 40, 66, 0.25f, 0.4f, 1, 0xF8D030, BODY_PICTURE },
            { DRESS, 27, 42, 0.7f, 0.66f, 1, 0xF8D030, BODY_PICTURE },
            { BROOCH, 162, 215, 0.5f, 0, 1, 0x28B0D8, BODY_PICTURE },
            { HAIR, 8, 34, 0.6f, 0, 1, 0xA05020, PICTURES },
            NO_BAND, NO_BAND } },
        { { // Waluigi, of Luigi's
            { CAP, 256, 290, 0.45f, 0, 1, 0x5020A0, HEAD_PICTURE },
            { SHIRT, 256, 290, 0.45f, 0, 1, 0x5020A0, BODY_PICTURE },
            { OVERALLS, 230, 251, 0.3f, 0, 0.4f, 0x18143C, BODY_PICTURE },
            NO_BAND, NO_BAND, NO_BAND } },
        { { // Daisy, of Peach's
            { DRESS, 30, 66, 0.6f, 0, 1, 0xF8B050, BODY_PICTURE }, // not the wood she is on, a paler orange
            { BROOCH, 162, 215, 0.5f, 0, 1, 0x28B0D8, BODY_PICTURE },
            { HAIR, 8, 27, 0.6f, 0, 1, 0xA05020, PICTURES },
            NO_BAND, NO_BAND, NO_BAND } },
    };

    float luma(const Rgb& c) { return (0.3f * c.c[0] + 0.59f * c.c[1] + 0.11f * c.c[2]) / 255; }
    Rgb rgb(uint32_t c) { return { { (float)(c >> 16 & 255), (float)(c >> 8 & 255), (float)(c & 255) } }; }

    // How much of band `b` a colour is, 0 to 1.
    float share(const Rgb& was, const Band& b) {
        const auto [r, g, bl] = was.c;
        const float hi = std::max({ r, g, bl }), lo = std::min({ r, g, bl }), chroma = hi - lo, v = hi / 255;
        if (b.saturation < 0) {
            return b.flat == 0 ? ramp(v, b.light + 0.08f, b.light) * ramp(r - bl, 40, 16) : // a dark brown is no black
                ramp(v, b.dark - 0.1f, b.dark) * ramp(hi > 0 ? chroma / hi : 1, 0.25f, 0.12f);
        }
        if (chroma < 6) {
            return 0;
        }
        float hue = hi == g ? 120 + 60 * (bl - r) / chroma : hi == r ? 60 * (g - bl) / chroma : 240 + 60 * (r - g) / chroma;
        if (hue > b.to + 8) {
            hue -= 360;
        }
        else if (hue < b.from - 8) {
            hue += 360;
        }
        return ramp(hue, b.from - 5, b.from) * ramp(hue, b.to + 4, b.to) * ramp(chroma / hi, b.saturation - 0.12f, b.saturation)
            * ramp(v, b.dark - 0.06f, b.dark) * (b.light >= 1 ? 1 : ramp(v, b.light + 0.06f, b.light));
    }
    // A colour of band `b` in `to`: it is taken as so much of the piece's own colour and white over it, so a shade stays a
    // shade, a shine a shine, and an edge that fades into white fades. The shades of a light colour are lifted: as dark as
    // a dark one's they would be dirt.
    Rgb turned(const Rgb& was, const Band& b, const Rgb& to) {
        const float hi = std::max({ was.c[0], was.c[1], was.c[2] }), lo = std::min({ was.c[0], was.c[1], was.c[2] });
        const float lift = luma(to) > 0.7f ? 0.7f : 1;
        float strength, white = 0;
        if (b.saturation < 0) {
            strength = b.flat == 0 ? 0.8f + hi / 255 * 1.5f : hi / 253;
        }
        else {
            const Rgb flat = rgb(b.flat);
            const float top = std::max({ flat.c[0], flat.c[1], flat.c[2] }), low = std::min({ flat.c[0], flat.c[1], flat.c[2] });
            strength = (hi - lo) / (top - low);
            white = std::max(0.0f, lo - strength * low);
        }
        strength = std::min(mp::same_math::pow(strength, lift), 1.2f);
        Rgb out;
        for (int i = 0; i < 3; i++) {
            out.c[i] = std::min(255.0f, to.c[i] * strength + white);
        }
        return out;
    }
    // The same in a picture, by how light it is alone: its shades are of other hues.
    Rgb drawn(const Rgb& was, const Band& b, const Rgb& to) {
        const float light = luma(was) / luma(rgb(b.flat)), strength = std::min(mp::same_math::pow(light, luma(to) > 0.7f ? 0.6f : 1.0f), 1.1f);
        const float white = std::min(std::max(light - 1.1f, 0.0f) * 60, 70.0f);
        Rgb out;
        for (int i = 0; i < 3; i++) {
            out.c[i] = std::min(255.0f, to.c[i] * strength + white);
        }
        return out;
    }
    // A colour of who wears `bands` at `place` in `look`.
    Rgb worn(const Rgb& was, const Bands& bands, const Look& look, uint16_t place) {
        float most = 0;
        const Band* mine = nullptr;
        const bool picture = (place & (PICTURES | TIE_PICTURE)) != 0;
        for (const Band& b : bands) {
            if (b.piece < 0 || (b.places & place) == 0) {
                continue;
            }
            const float part = share(was, b);
            if (part > most) {
                most = part;
                mine = &b;
            }
        }
        if (mine == nullptr || look[mine->piece] == OWN) {
            return was;
        }
        const Rgb to = rgb(look[mine->piece]), now = picture ? drawn(was, *mine, to) : turned(was, *mine, to);
        Rgb out;
        for (int i = 0; i < 3; i++) {
            out.c[i] = was.c[i] + (now.c[i] - was.c[i]) * most;
        }
        return out;
    }

    // A pixel surely of `piece`, however dark: its band asks for a brightness that keeps hair and skin out.
    Rgb surely(const Rgb& was, const Bands& bands, const Look& look, int piece) {
        const auto band = std::ranges::find(bands, piece, &Band::piece);
        return band == bands.end() || look[piece] == OWN ? was : drawn(was, *band, rgb(look[piece]));
    }
    // A pixel where a blue letter's edge and the yellow cap run into each other: as much of it as is yellow turns with the
    // cap, as much as is blue with the letter, and the rest, the letter's white, stays.
    Rgb lettered(const Rgb& was, const Bands& bands, const Look& look) {
        const auto letter = std::ranges::find(bands, (int)EMBLEM, &Band::piece);
        if (std::min({ was.c[0], was.c[1], was.c[2] }) < 0.25f * was.c[2] && share(was, *letter) > 0.9f) {
            return look[EMBLEM] == OWN ? was : drawn(was, *letter, rgb(look[EMBLEM]));
        }
        Rgb out = was;
        const auto turn = [&](int piece, float much, const Rgb& pure) {
            const auto band = std::ranges::find(bands, piece, &Band::piece);
            if (much <= 0 || band == bands.end() || look[piece] == OWN) {
                return;
            }
            const Rgb now = rgb(look[piece]);
            for (int i = 0; i < 3; i++) {
                out.c[i] = std::clamp(out.c[i] + much * (now.c[i] - pure.c[i]), 0.0f, 255.0f);
            }
        };
        const auto [r, g, b] = was.c;
        const float yellow = (std::max(r, g) - b) / 255, blue = (b - std::max(r, g)) / 104;
        turn(CAP, yellow, { { yellow > 0 ? (r - b) / yellow : 0, yellow > 0 ? (g - b) / yellow : 0, 0 } });
        turn(EMBLEM, std::min(blue, 1.2f), rgb(0x182880));
        return out;
    }

    // The same where Wario's shirt and overalls do: it is the one it has more of, as bright as the two are in it.
    Rgb seamed(const Rgb& was, const Bands& bands, const Look& look) {
        const Rgb shirt = rgb(std::ranges::find(bands, (int)SHIRT, &Band::piece)->flat);
        const Rgb overalls = rgb(std::ranges::find(bands, (int)OVERALLS, &Band::piece)->flat);
        const auto dot = [](const Rgb& a, const Rgb& b) { return a.c[0] * b.c[0] + a.c[1] * b.c[1] + a.c[2] * b.c[2]; };
        const float ss = dot(shirt, shirt), oo = dot(overalls, overalls), so = dot(shirt, overalls), s = dot(was, shirt), o = dot(was, overalls);
        const float much[2] = { std::clamp((s * oo - o * so) / (ss * oo - so * so), 0.0f, 1.0f),
            std::clamp((o * ss - s * so) / (ss * oo - so * so), 0.0f, 1.0f) };
        const int piece = much[0] >= much[1] ? SHIRT : OVERALLS;
        const Rgb to = look[piece] != OWN ? rgb(look[piece]) : piece == SHIRT ? shirt : overalls;
        Rgb out;
        for (int i = 0; i < 3; i++) {
            out.c[i] = std::min(255.0f, to.c[i] * std::min(much[0] + much[1], 1.0f));
        }
        return out;
    }

    // The pixels that are Mario's M or Luigi's L (Waluigi's where he is made of him), which are of their cap's colour, on white: the groups of it with white
    // around them, clear of the picture's top and bottom. They keep that colour on a cap of another.
    std::vector<bool> letters(int w, int h, int wears, auto&& colour) {
        std::vector<bool> letter(w * h);
        if (wears != MARIO && wears != LUIGI && wears != WALUIGI_OF_LUIGI) {
            return letter;
        }
        std::vector<bool> cap(w * h), seen(w * h);
        for (int i = 0; i < w * h; i++) {
            cap[i] = share(colour(i), WEARS[wears][CAP]) > 0.4f;
        }
        for (int start = 0; start < w * h; start++) {
            if (seen[start] || !cap[start]) {
                continue;
            }
            std::vector<int> group{ start };
            seen[start] = true;
            int white = 0, other = 0;
            bool inside = true;
            for (size_t n = 0; n < group.size(); n++) {
                const int x = group[n] % w, y = group[n] / w;
                inside = inside && y > 0 && y < h - 1;
                for (const auto& [dx, dy] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
                    if (x + dx < 0 || x + dx >= w || y + dy < 0 || y + dy >= h) {
                        continue;
                    }
                    const int at = (y + dy) * w + x + dx;
                    if (!cap[at]) {
                        const Rgb c = colour(at);
                        (std::min({ c.c[0], c.c[1], c.c[2] }) >= 0x80 ? white : other)++;
                    }
                    else if (!seen[at]) {
                        seen[at] = true;
                        group.push_back(at);
                    }
                }
            }
            if (inside && group.size() >= 3 && white >= 4 && white > 4 * other) {
                for (int at : group) {
                    letter[at] = true;
                }
            }
        }
        return letter;
    }

    // The pixels of Donkey Kong's that are of his fur's very brown and are none of it: his lips' line, his eyes in a small
    // picture and the like. A patch of that brown is fur if some of it has nothing else round it, as no line has, or if it
    // is at the outline of a picture of him, beside its clear pixels: a tuft that comes out from under a hat.
    std::vector<bool> no_fur(int w, int h, int wears, auto&& colour, auto&& clear) {
        const Band& band = WEARS[wears][FUR];
        std::vector<bool> brown(w * h), deep(w * h), seen(w * h), out(w * h);
        const auto near = [&](int i, int step, auto&& each) { // the pixels round it, or for a step of 2 its four neighbours
            for (int d = step - 1; d < 9; d += step) {
                const int x = i % w + d % 3 - 1, y = i / w + d / 3 - 1;
                if (x >= 0 && x < w && y >= 0 && y < h) {
                    each(y * w + x);
                }
            }
        };
        const auto patch = [&](int start, const std::vector<bool>& of) {
            std::vector<int> group{ start };
            seen[start] = true;
            for (size_t n = 0; n < group.size(); n++) {
                near(group[n], 2, [&](int at) {
                    if (of[at] && !seen[at]) {
                        seen[at] = true;
                        group.push_back(at);
                    }
                });
            }
            return group;
        };
        for (int i = 0; i < w * h; i++) {
            brown[i] = !clear(i) && share(colour(i), band) > 0;
        }
        for (int i = 0; i < w * h; i++) {
            deep[i] = true;
            near(i, 1, [&](int at) { deep[i] = deep[i] && brown[at]; });
        }
        std::vector<bool> fur(w * h);
        for (int i = 0; i < w * h; i++) {
            if (deep[i] && !seen[i]) {
                const std::vector<int> group = patch(i, deep);
                for (int at : group) {
                    fur[at] = group.size() >= 6; // a line has a pixel or two so where it bends
                }
            }
        }
        seen.assign(w * h, false);
        for (int i = 0; i < w * h; i++) {
            if (!brown[i] || seen[i]) {
                continue;
            }
            const std::vector<int> group = patch(i, brown);
            const bool his = std::ranges::any_of(group, [&](int at) {
                bool outline = false;
                near(at, 2, [&](int by) { outline = outline || clear(by); });
                return fur[at] || outline;
            });
            for (int at : group) {
                out[at] = !his;
            }
        }
        return out;
    }

    // Whose a model's texture is, by its name, and whether it is their face. The things they ride and throw stay as they
    // are: each one's is of the colour that one is known by.
    struct Owner {
        int who = NOBODY;
        bool face = false;
        bool ring = false; // their face in a bubble, whose ring isn't theirs
        bool skirt = false; // Peach's at a middle distance, dark with light scallops, where her dress is light with dark ones
        int nose = 0; // a whole picture of them, on a board: the row their cap ends at, and the one below which
        int feet = 0; // red is Mario's shoes, not his shirt
        int wears = 0; // whose clothes, of WEARS: `who`'s, or one of its two more
        int cap = 0; // a drawing of them on a card: the row their cap ends at (CARD all of it, a head)
        bool sign = false; // their face on a minigame's sign, whose ground of one colour isn't theirs
        int hair = 0, hair_end = 0; // the rows of a drawing Peach's hair is in, under her crown or a hat with gold on it
        bool hairy = false; // a texture of Peach's crown and her hair
    };
    constexpr int CARD = 1 << 16;
    // The drawings of them that are all on one face of a model: the row their cap ends at in each.
    int cap_of(std::string_view name) {
        static constexpr struct { std::string_view name; int cap; } caps[] = { { "c000b_0", 12 }, { "c001b_0", 11 },
            { "c002b_0", 12 }, { "c004b_0", 15 }, { "c300b_0", 12 }, { "c301b_0", 12 }, { "c000b_1", CARD },
            { "c001b_1", CARD }, { "c002b_1", CARD }, { "c004b_1", CARD }, { "c300b_1", CARD }, { "c301b_1", CARD },
            { "w2ku_", CARD }, { "w3ku_", CARD }, { "w5ku_", CARD }, { "kuppa_", CARD }, { "111_", CARD },
            { "ic_", CARD }, { "m227_K", CARD } };
        for (const auto& c : caps) {
            if (name.starts_with(c.name)) {
                return c.cap;
            }
        }
        // MP2's in their own clothes and its costumes.
        if (name.starts_with("n_") || (name.size() > 3 && name[0] == 'w' && name[1] >= '1' && name[1] <= '5' && name[2] == '_')) {
            return name.find("wario") != name.npos ? 18 : name.find("luige") != name.npos ? 14 : 16;
        }
        return 0;
    }

    // The rows Peach's hair is in on such a drawing, from the first to the one after the last: her own and in MP2's costumes,
    // then the same in the Bowser Suit.
    std::pair<int, int> hair_of(std::string_view name) {
        static constexpr struct { std::string_view name; int from, to; } hairs[] = { { "c002b_0", 5, 11 }, { "n_peach", 8, 13 },
            { "w1_peach", 9, 13 }, { "w2_peach", 10, 13 }, { "w3_peach", 8, 13 }, { "w4_peach", 8, 13 }, { "w5_peach", 11, 13 },
            { "c002b_1", 9, 17 }, { "kuppa_peach", 8, 17 }, { "w2ku_peach", 11, 17 }, { "w3ku_peach", 11, 17 }, { "w5ku_peach", 13, 17 } };
        const auto h = std::ranges::find_if(hairs, [&](const auto& h) { return name.starts_with(h.name); });
        return h == std::end(hairs) ? std::pair{ 0, 0 } : std::pair{ h->from, h->to };
    }

    Owner owner_of(std::string_view name) {
        if (name.ends_with("_DEF")) {
            name.remove_suffix(4);
        }
        const auto starts = [&](std::string_view s) { return name.starts_with(s); };
        // c<number><level>_<texture>, as MP2's and MP3's players' models have them, and their pictures on a card (b).
        if (name.size() > 5 && name[0] == 'c' && (name[4] == 'l' || name[4] == 'm' || name[4] == 'n' || name[4] == 'b')) {
            static constexpr struct { std::string_view number; int who; } numbers[] = { { "000", MARIO }, { "001", LUIGI },
                { "002", PEACH }, { "004", WARIO }, { "005", DK }, { "300", WALUIGI }, { "301", DAISY }, { "080", MARIO }, { "081", LUIGI }, { "082", PEACH }, { "084", WARIO }, { "085", DK } };
            for (const auto& n : numbers) {
                if (name.substr(1, 3) == n.number) {
                    return { n.who, name.substr(5) == "_0" && name[4] != 'b', false, name.starts_with("c002m_1") };
                }
            }
            return {};
        }
        // MP1's players', and what the minigames have of them by name.
        static constexpr struct { std::string_view name; int who; bool whole = false, face = false; } known[] = {
            { "ma_l_3", MARIO, false, true }, { "ma_l_", MARIO }, { "ma", MARIO, true }, { "mario_kao2", MARIO },
            { "mario_kao", MARIO }, { "ma_pin", MARIO }, { "001_fu", LUIGI }, { "luigi_kao", LUIGI }, { "luigi_capLOD", LUIGI },
            { "luigi_lod", LUIGI, false, true }, { "lu", LUIGI, true }, { "lu_face1", LUIGI }, { "lu_pin", LUIGI },
            { "pe_lod1", PEACH, false, true }, { "pe_lod", PEACH },
            { "peach_8", PEACH, false, true }, { "peach_", PEACH }, { "wario_", WARIO },
            { "c005tex_new", DK }, { "donky", DK }, { "donlod_", DK }, { "ng00", MARIO }, { "ng01", LUIGI }, { "ng02", WARIO },
            { "ng03", PEACH, false, true }, { "ng05", DK }, { "waruigi", WALUIGI }, { "waruiji", WALUIGI },
            { "donkey", DK, true }, { "ruigi", LUIGI, true }, { "111_mario", MARIO }, { "111_ruige", LUIGI },
            { "111_peach", PEACH }, { "111_wario", WARIO }, { "111_donky", DK },
        };
        for (const auto& k : known) {
            if (k.whole ? name == k.name : starts(k.name)) {
                return { k.who, k.face, k.name.starts_with("111_") };
            }
        }
        // A minigame's signs, one of each.
        static constexpr struct { std::string_view name; int who; } signs[] = { { "m227_Km1", MARIO }, { "m227_Kl2", LUIGI },
            { "m227_Kp3", PEACH }, { "m227_Kw5", WARIO }, { "m227_Kd6", DK }, { "m227_Kw7", WALUIGI }, { "m227_Kd8", DAISY } };
        for (const auto& s : signs) {
            if (name == s.name) {
                return { .who = s.who, .sign = true };
            }
        }
        // Archer-ival's target boards: each running, on wood.
        static constexpr struct { std::string_view name; int who, nose, feet = 48; } boards[] = { { "mato_m", MARIO, 17, 27 },
            { "mato_l", LUIGI, 14 }, { "mato_p", PEACH, 16 }, { "mato_w", WARIO, 16 }, { "mato_d", DK, 16 } };
        for (const auto& b : boards) {
            if (name == b.name) {
                return { b.who, false, false, false, b.nose, b.feet };
            }
        }
        // Pictures of them in a minigame or on a board, <what>_<name> or <name><number>.
        for (std::string_view what : { "ic_", "kao_", "n_", "w1_", "w2_", "w3_", "w4_", "w5_", "w2ku_", "w3ku_",
                 "w5ku_", "kuppa_", "" }) {
            if (!starts(what)) {
                continue;
            }
            const std::string_view rest = name.substr(what.size());
            static constexpr struct { std::string_view name; int who; } names[] = { { "mario", MARIO }, { "luigi", LUIGI },
                { "luige", LUIGI }, { "peach", PEACH }, { "waluigi", WALUIGI }, { "wario", WARIO }, { "donkey", DK },
                { "donky", DK }, { "daigi", DAISY }, { "deigi", DAISY }, { "daisy", DAISY } };
            for (const auto& n : names) {
                // Their name alone, or a number after it: not a floor's or an eye's named for them.
                if (rest.starts_with(n.name) && (rest.size() == n.name.size() || rest[n.name.size()] == '_'
                        || rest[n.name.size()] == '.' || (rest[n.name.size()] >= '0' && rest[n.name.size()] <= '9'))
                    && (!what.empty() || rest.size() == n.name.size() || rest[n.name.size()] != '_')) {
                    return { n.who };
                }
            }
            if (!what.empty()) {
                return {};
            }
        }
        return {};
    }

    // Waluigi's or Daisy's, where src/combined.cpp made a model of theirs of another character's: its textures are named
    // as that one's, but for a W or a D at the end or, where that makes two alike, at the start (own_names). The name
    // is made that character's again, as their clothes are where that one's were; a head put on is their own (c300,
    // c301). One made for a Party Extras' character has a digit there, and is no one's here.
    int made_for(std::string& name) {
        if (name.size() < 6) {
            return NOBODY;
        }
        const std::string_view end = std::string_view(name).substr(name.size() - 4);
        if (end == "_DEW" || end == "_DED") {
            const int who = end == "_DEW" ? WALUIGI : DAISY; // before `end`, which is of the name, changes with it
            name.back() = 'F';
            return who;
        }
        if (end.starts_with("_DE") && end[3] >= '0' && end[3] <= '9') {
            name.clear();
            return NOBODY;
        }
        if ((name[0] == 'W' || name[0] == 'D') && (name[1] == '0' || name[1] == '3') && name[2] == '0' && name[5] == '_') {
            const int who = name[0] == 'W' ? WALUIGI : DAISY;
            name[0] = 'c';
            return who;
        }
        return NOBODY;
    }

    // A model's meshes as the bands' places have them.
    uint8_t mesh_place(std::string_view name, bool lady, bool men_too) {
        const auto has = [&](std::string_view s) { return name.find(s) != name.npos; };
        if (has("atama") || has("atanma") || name == "head" || name.ends_with("_head") || name.ends_with("-head")
            || name.ends_with("-head_1") || name == "bmerge1" || name.ends_with("-bmerge1")
            || (!men_too && (has("bmerge10") || has("cone7_2") || has("cone7_3")))) {
            return HEAD;
        }
        return lady && (has("bmerge13") || has("bmerge14") || has("bmerge15") || has("bmerge16") || has("bmerge17") || has("bmerge18"))
            ? HANDS : BODY;
    }

    // Whether a mesh is a part of a character: not of a suit or a thing they are in, which has their head on.
    bool body_part(std::string_view name) {
        return !name.starts_with("pengin") && std::ranges::any_of(std::to_array<std::string_view>({ "asi", "sune", "ude", "-te", "karada",
            "atama", "atanma", "head", "bmerge", "cone", "cyl", "octa", "skirt", "cube1", "cube11" }),
            [&](std::string_view part) { return name.find(part) != name.npos; });
    }

    // A texture of theirs in a model.
    struct Worn : Texture { Owner owner; };

    // What each character's pieces become, null for one who is as they are.
    using Looks = std::array<const Look*, 8>;

    bool model(std::span<uint8_t> form, const Looks& looks) {
        std::vector<Chunk> chunks;
        for (size_t at = 12; at + 8 <= form.size();) {
            const size_t size = u32(form, at + 4), data = at + 8;
            if (size > form.size() - data) {
                break;
            }
            chunks.push_back({ u32(form, at), form.subspan(data, size) });
            at = data + size + (size & 1);
        }
        std::vector<std::string> named;
        std::vector<int> made;
        for (const Chunk& c : chunks) {
            const size_t count = c.tag == STRG ? u16(c.data, 0) : 0;
            for (size_t i = 0, p = 2 + count; i < count && 2 + i < c.data.size() && p + c.data[2 + i] <= c.data.size(); i++) {
                made.push_back(made_for(named.emplace_back((const char*)c.data.data() + p, c.data[2 + i])));
                p += c.data[2 + i];
            }
        }
        const std::vector<std::string_view> names(named.begin(), named.end());
        std::vector<Worn> textures;
        bool guests[2]{}, bodies[8]{}, body = false, others = false, painted = false;
        for (const Chunk& t : chunks) {
            const uint16_t id = u16(t.data, 0);
            if (t.tag != BMP1 || t.data.size() <= 17 || id >= names.size()) {
                continue;
            }
            const std::string_view name = names[id];
            // One in a board outfit, whose textures combined_outfit names "o" and its number.
            if (name.size() > 6 && name[0] == 'o' && name[1] >= '0' && name[1] <= '9' && owner_of(name.substr(3)).who != NOBODY) {
                return false;
            }
            const size_t w = u16(t.data, 5), h = u16(t.data, 7), bytes = std::min<size_t>(u32(t.data, 13), t.data.size() - 17);
            Owner owner = owner_of(name);
            if (owner.ring && made[id] != NOBODY) {
                owner.who = made[id]; // the bubble another's, but the head in it their own (guest_bubble)
            }
            owner.wears = owner.who == DK && (name.starts_with("c005b") || name.starts_with("111_") || name.starts_with("ic_")
                || name.starts_with("n_") || name.starts_with("m227_") || name.starts_with("donkey")) ? DK_PAINTED : owner.who;
            owner.cap = cap_of(name);
            std::tie(owner.hair, owner.hair_end) = hair_of(name);
            if ((name.starts_with("111_") || name.starts_with("ic_") || owner.sign) && owner.who != NOBODY && owner.who != DK) {
                owner.nose = owner.feet = CARD; // their head, painted as the pictures are
            }
            else if (name == "peach_DEF" && w >= 32) { // a portrait, her dress below her chin
                owner.nose = (int)h * 25 / 32;
                owner.feet = CARD;
            }
            owner.hairy = owner.who == PEACH && (name.starts_with("peach_3") || name == "peach_DEF");
            if (owner.who != NOBODY && made[id] != NOBODY && made[id] != owner.who) {
                const bool of_his = owner.who == (made[id] == WALUIGI ? LUIGI : PEACH); // or it is no one's in this model
                owner.wears = made[id] == WALUIGI ? WALUIGI_OF_LUIGI : DAISY_OF_PEACH;
                owner.who = of_his ? made[id] : NOBODY;
            }
            guests[0] = guests[0] || name.starts_with("c300");
            guests[1] = guests[1] || name.starts_with("c301");
            if (owner.who != NOBODY && !owner.face && name[0] == 'c') {
                bodies[owner.who] = true;
                body = body || name[4] == 'l' || name[4] == 'm' || name[4] == 'n';
            }
            others = others || (name.size() > 5 && name[0] == 'c' && name[1] == '1' && name.ends_with("_DEF") && name[4] == 'n');
            // Some of a set of icons have no palette, but each texel's own colour: their size at 9, the first at 13.
            if (t.data[3] == 0x27 && owner.nose == CARD && looks[owner.who] != nullptr && 13 + 4 * w * h <= t.data.size()) {
                for (size_t i = 0; i < w * h; i++) {
                    uint8_t* at = &t.data[13 + 4 * i];
                    const Rgb was = Rgba32::read(at), now = worn(was, DRAWN[owner.wears], *looks[owner.who], HEAD_PICTURE);
                    if (at[3] != 0 && !(now == was)) {
                        Rgba32::write(at, now);
                        painted = true;
                    }
                }
            }
            const int bits = w * h == 0 ? 0 : (int)(bytes * 8 / (w * h));
            if (owner.who == NOBODY || t.data[3] != 0x28 || (bits != 4 && bits != 8)) {
                continue;
            }
            textures.push_back({ { id, w, h, t.data.subspan(17, bytes), bits, u16(t.data, 9), std::vector<uint8_t>(w * h), owner.face }, owner });
        }
        // A thing one of them is in or on, named for them: the thing keeps its colour.
        Meshes meshes(chunks, names);
        if (body) { // but for what their head shows, as Peach's hair in one of MP3's
            std::erase_if(textures, [&](const Worn& t) {
                return names[t.id][0] != 'c' && std::ranges::none_of(meshes.meshes, [&](const Meshes::Mesh& m) {
                    return body_part(m.name) && mesh_place(m.name, false, false) == HEAD && meshes.shows(m, [&](uint16_t id) { return id == t.id; });
                });
            });
        }
        // Daisy or Waluigi in another's place in a minigame, with a face named as that one's, and Party Extras' characters
        // likewise (src/combined.cpp's slot_dirs): such a face is not that one's.
        for (Worn& t : textures) {
            const std::string_view name = names[t.id];
            if (t.owner.face && (guests[0] || guests[1])) {
                t.owner.who = guests[0] ? WALUIGI : DAISY;
            }
            else if (t.owner.face && name[0] == 'c' && others && !bodies[t.owner.who]) {
                return false;
            }
        }
        std::erase_if(textures, [&](const Worn& t) { return t.owner.who == YOSHI || looks[t.owner.who] == nullptr; });
        if (textures.empty()) {
            return painted;
        }
        const int who = textures[0].owner.who;
        const bool one = std::all_of(textures.begin(), textures.end(), [&](const Worn& t) { return t.owner.who == who; });
        std::vector<uint8_t> plain;
        for (const Chunk& c : chunks) {
            if (c.tag == COL1) {
                plain.resize(u16(c.data, 0));
            }
        }
        const auto palette_of = [&](const Worn& t) {
            const auto p = std::find_if(chunks.begin(), chunks.end(), [&](const Chunk& c) { return c.tag == PAL1 && u16(c.data, 0) == t.palette; });
            return p == chunks.end() || p->data.size() <= 4 ? std::span<uint8_t>{} : p->data.subspan(4);
        };
        const auto texel = [&](const Worn& t, size_t i) {
            const std::span<uint8_t> palette = palette_of(t);
            const size_t entry = Pixels{ t.pixels, t.bits }.get(i);
            return 4 * entry + 4 <= palette.size() ? Rgba32::read(&palette[4 * entry]) : Rgb{};
        };
        const bool atama = std::ranges::any_of(meshes.meshes, [](const Meshes::Mesh& m) { return m.name.find("atama") != m.name.npos; });
        // A mesh named for no part of them that shows their face is their head, alone or on what they ride: a car, a sled, a boat.
        const auto head = [&](const Meshes::Mesh& m) {
            return !body_part(m.name) && meshes.shows(m, [&](uint16_t id) {
                return std::ranges::any_of(textures, [&](const Worn& t) { return t.id == id && t.owner.face; });
            });
        };
        meshes.place([&](const Meshes::Mesh& m) { return head(m) ? (uint8_t)HEAD : mesh_place(m.name, who == PEACH || who == DAISY, atama); },
            [&](const Meshes::Mesh& m) { return body_part(m.name) || head(m); });
        meshes.find_places(textures, plain);
        if (const Look& look = *looks[who]; one && (who == MARIO || who == LUIGI || who == WARIO || who == WALUIGI)
                && look[CAP] != look[SHIRT]) {
            for (const auto& [place, piece] : { std::pair{ BODY, SHIRT }, { HEAD, CAP } }) {
                meshes.part(textures, (uint8_t)place, 2, [&](const Worn& t, size_t i) { return share(texel(t, i), WEARS[t.owner.wears][piece]); }, texel);
                meshes.find_places(textures, plain);
            }
        }
        meshes.spread(textures);

        // A lady's hat cut from her skirt's cloth, as her explorer's one is, turns with the skirt.
        for (const Meshes::Mesh& m : meshes.meshes) {
            for (size_t f = m.first; m.name.find("skirt") != m.name.npos && f < m.first + m.count && f < meshes.at.size(); f++) {
                const Meshes::Face face{ BODY, meshes.at[f], meshes.faces[meshes.at[f] + 1] == 0x35 ? 4 : 3, true };
                if (Worn* t = meshes.of(face, textures); t != nullptr && !t->owner.face) {
                    std::ranges::replace(t->on, (uint8_t)HEAD, (uint8_t)(HEAD | BODY));
                }
            }
        }

        bool changed = false;
        for (const Chunk& p : chunks) {
            if (p.tag != PAL1 || p.data.size() <= 4) {
                continue;
            }
            const std::span<uint8_t> palette = p.data.subspan(4);
            std::vector<Pixels> pixels;
            std::vector<const Worn*> theirs;
            std::vector<std::vector<bool>> kept;
            for (const Worn& t : textures) {
                if (t.palette == u16(p.data, 0)) {
                    pixels.push_back({ t.pixels, t.bits });
                    theirs.push_back(&t);
                    const auto entry = [&](size_t i) { return 4 * (size_t)pixels.back().get(i); };
                    const auto shown = [&](int i) {
                        const size_t at = entry(i); // a clear one is no white
                        return at + 4 <= palette.size() && palette[at + 3] != 0 ? Rgba32::read(&palette[at]) : Rgb{};
                    };
                    const auto clear = [&](int i) { return entry(i) + 4 <= palette.size() && palette[entry(i) + 3] == 0; };
                    kept.push_back(t.owner.who == DK && t.owner.nose == 0 ? no_fur((int)t.w, (int)t.h, t.owner.wears, shown, clear)
                        : t.owner.face ? std::vector<bool>(t.w * t.h) : letters((int)t.w, (int)t.h, t.owner.wears, shown));
                    for (size_t i = 0; t.owner.ring && i < t.w * t.h; i++) {
                        const float x = (i % t.w + 0.5f) / t.w - 0.5f, y = (i / t.w + 0.5f) / t.h - 0.5f;
                        kept.back()[i] = kept.back()[i] || x * x + y * y > 0.39f * 0.39f;
                    }
                    if (t.owner.sign || t.owner.ring) { // the ground at a corner in the sign's frame, at the bubble's left side
                        const std::vector<bool> behind = grounds(t.w, t.h, t.owner.sign ? 2 * t.w + 2 : t.h / 2 * t.w + t.w / 10, shown);
                        std::transform(behind.begin(), behind.end(), kept.back().begin(), kept.back().begin(), std::logical_or<>());
                    }
                    for (size_t i = 0; bowser_suit(names[t.id]) && i < t.w * t.h; i++) {
                        kept.back()[i] = kept.back()[i] || of_shell(shown((int)i));
                    }
                }
            }
            if (pixels.empty()) {
                continue;
            }
            changed = recolour_pixels<Rgba32>(pixels, palette, u16(p.data, 2), [&](const Rgb& c, size_t part, size_t i) {
                const Worn& t = *theirs[part];
                if (i >= t.on.size() || kept[part][i]) {
                    return c;
                }
                // A texel only the head shows is the head's; one nothing shows is no matter.
                const uint16_t place = t.owner.face || ((int)(i / t.w) >= t.owner.hair && (int)(i / t.w) < t.owner.hair_end) ? FACE
                    : t.owner.nose != 0 ? (i / t.w < (size_t)t.owner.nose ? HEAD_PICTURE : BODY_PICTURE)
                    : t.owner.cap != 0 ? (i / t.w < (size_t)t.owner.cap ? HEAD : BODY) : t.on[i] == HEAD ? (t.owner.hairy ? HAIRY : HEAD)
                    : t.on[i] == HANDS ? HANDS : t.on[i] == 0 ? HEAD | BODY : BODY;
                Look look = *looks[t.owner.who];
                if (t.owner.wears == DAISY_OF_PEACH && look[TRIM] == OWN) {
                    look[TRIM] = 0xFAFAFA; // her own is white, and Peach's is turned as her dress is
                }
                if (t.owner.skirt) {
                    std::swap(look[DRESS], look[TRIM]);
                }
                if (t.owner.nose != 0 && i / t.w >= (size_t)t.owner.feet) {
                    look[SHIRT] = OWN;
                }
                return worn(c, (t.owner.nose != 0 ? DRAWN : WEARS)[t.owner.wears], look, place);
            }) || changed;
        }
        // Its plain colours, where it is one character's alone: those of a made model's body, which another's head may be on.
        const auto of_another = std::ranges::find_if(textures, [&](const Worn& t) { return t.owner.wears != who; });
        const Bands& wears = WEARS[of_another == textures.end() ? who : of_another->owner.wears];
        for (const Chunk& c : chunks) {
            for (size_t i = 0; one && c.tag == COL1 && i < plain.size() && 6 + 4 * i <= c.data.size(); i++) {
                if (plain[i] == 0) {
                    continue;
                }
                const Rgb was = Rgba32::read(&c.data[2 + 4 * i]);
                Rgb now = worn(was, wears, *looks[who], plain[i] == HEAD ? HEAD_PLAIN : BODY_PLAIN);
                if (!(now == was)) {
                    // The games draw it about squared, purer than the textures beside it: as pure as they are, as bright as it is.
                    const float hi = std::max({ now.c[0], now.c[1], now.c[2] });
                    for (float& channel : now.c) {
                        channel = hi > 0 ? hi * std::sqrt(channel / hi) : 0;
                    }
                    Rgba32::write(&c.data[2 + 4 * i], now);
                    changed = true;
                }
            }
        }
        return changed;
    }

    // A part of a picture that is a character's: `left` to `bottom` in the frame at `at` (a place in the file), and where
    // their face is in it, as character_files.h has it.
    struct Part { int who; size_t at; int w, h, left, top, right, bottom, nose, chin, face_left, face_right; character_files::Kind kind; };

    std::vector<Part> parts_of(std::span<const uint8_t> f, const Looks& looks) {
        std::vector<Part> parts;
        const int frames = u16(f, 0x10), bits = f[0x19];
        const size_t palette = u32(f, 0xC);
        const auto of_size = std::ranges::equal_range(character_files::PICTURES, (uint32_t)f.size(), {}, &character_files::Picture::size);
        if (!of_size.empty()) {
            const uint32_t h = hash(f);
            for (const character_files::Picture& p : of_size) {
                if (p.hash != h || looks[p.who] == nullptr) {
                    continue;
                }
                // One of several frames has the same character in each.
                for (int i = 0; i < std::max(frames, 1); i++) {
                    const size_t entry = 0x20 + 12 * (size_t)i;
                    const bool one = frames < 2;
                    const int w = u16(f, one ? 0x14 : entry + 4), rows = u16(f, one ? 0x16 : entry + 6);
                    parts.push_back({ p.who, u32(f, one ? 8 : entry), w, rows, p.left, p.top, p.right ? p.right : w,
                        p.right ? p.bottom : rows, p.nose, p.chin, p.face_left, p.face_right, p.kind });
                }
            }
        }
        if (!parts.empty() || frames < 2 || f.size() < 0x20 + 12 * (size_t)frames || (bits != 4 && bits != 8)) {
            return parts;
        }
        for (const character_files::Strip& s : character_files::STRIPS) {
            const size_t entry = 0x20 + 12 * (size_t)s.frame, bytes = (size_t)s.width * s.height * bits / 8;
            if (frames != s.frames || looks[s.who] == nullptr || u16(f, entry + 4) != s.width || u16(f, entry + 6) != s.height) {
                continue;
            }
            const size_t at = u32(f, entry);
            if (at + bytes > palette || palette >= f.size()
                || (hash(f.subspan(at, bytes)) != s.hash && !alike(f, at, s.width, s.height, s.like))) {
                continue;
            }
            parts.push_back({ s.who, at, s.width, s.height, 0, 0, s.width, s.height, s.nose, s.chin, s.face_left, s.face_right, s.kind });
        }
        return parts;
    }

    // What Wario's bands leave out of his yellow: they keep off his hair and skin, which are nearly as orange, and so off the
    // cap's own dark outline and the edges of its W too. Those are known by what they are next to.
    void wario_edges(const Part& p, const std::vector<uint16_t>& places, std::vector<uint16_t>& out, auto&& colour) {
        const Bands& bands = DRAWN[WARIO];
        const auto hue = [](const Rgb& c) { // of a yellow or an orange, -1 for another
            const auto [r, g, b] = c.c;
            return r >= g && g >= b && r > b ? 60 * (g - b) / (r - b) : g > r && r > b && g - r < 0.2f * (g - b) ? 66.0f : -1.0f;
        };
        const auto saturation = [](const Rgb& c) {
            const float hi = std::max({ c.c[0], c.c[1], c.c[2] });
            return hi > 0 ? (hi - std::min({ c.c[0], c.c[1], c.c[2] })) / hi : 0;
        };
        const auto next_to = [&](int i, auto&& of_it) {
            for (int d = 0; d < 9; d++) {
                const int x = i % p.w + d % 3 - 1, y = i / p.w + d / 3 - 1;
                if (d != 4 && x >= p.left && x < std::min(p.right, p.w) && y >= p.top && y < std::min(p.bottom, p.h) && of_it(y * p.w + x)) {
                    return true;
                }
            }
            return false;
        };
        std::vector<uint16_t> sure(p.w * p.h);
        for (int i = 0; i < p.w * p.h; i++) {
            if ((out[i] == HEAD_PICTURE || out[i] == BODY_PICTURE) && std::max(share(colour(i), bands[0]), share(colour(i), bands[1])) > 0.5f) {
                sure[i] = out[i] == HEAD_PICTURE ? CAP_PICTURE : SHIRT_PICTURE;
            }
        }
        // The outline, two pixels deep, and a shade of plain yellow as far as it goes. What is under the cap is hair, and redder.
        for (int deep = 0; deep < 16; deep++) {
            const std::vector<uint16_t> was = sure;
            for (int i = 0; i < p.w * p.h; i++) {
                const Rgb c = colour(i);
                const float h = hue(c);
                const bool shaded = h >= 36 && saturation(c) >= 0.68f && c.c[0] < 200; // no skin of his is as yellow when dark
                if (was[i] != 0 || places[i] == 0 || c.c[0] < 40 || h < 18 || saturation(c) < 0.6f || (deep >= 2 && !shaded && (h < 38 || saturation(c) < 0.85f))) {
                    continue;
                }
                // Over the cap there is no hair, nor skin: any orange there, down to the darkest, is its edge.
                const bool over = places[i] == HEAD_PICTURE && i >= p.w && std::max(colour(i - p.w).c[0], colour(i - p.w).c[1]) < 0.7f * c.c[0]
                    && next_to(i, [&](int at) { return was[at] == CAP_PICTURE && at / p.w > i / p.w; });
                // Nor is there between its side and the dark behind him.
                const auto side = [&](int at, int behind) {
                    return was[at] == CAP_PICTURE && std::max(colour(behind).c[0], colour(behind).c[1]) < 0.3f * c.c[0];
                };
                const int x = i % p.w;
                if (over || (h >= 32 && places[i] == HEAD_PICTURE && x > 0 && x + 1 < p.w && (side(i - 1, i + 1) || side(i + 1, i - 1)))) {
                    sure[i] = CAP_PICTURE;
                    continue;
                }
                if (!shaded && (h < 28 || saturation(c) < (h < 40 ? 0.8f : 0.6f))) {
                    continue;
                }
                for (const uint16_t piece : { CAP_PICTURE, SHIRT_PICTURE }) {
                    // Under the cap, not beside it, is where his hair and ears are.
                    const bool under = h >= 34 && (piece != CAP_PICTURE || (c.c[0] >= 100 && saturation(c) >= 0.68f));
                    if (next_to(i, [&](int at) { return was[at] == piece && (under || at / p.w >= i / p.w); })) {
                        sure[i] = piece;
                        break;
                    }
                }
            }
        }
        // The W's pixels, by the cap: a blue eye is not.
        std::vector<bool> blue(p.w * p.h);
        for (int i = 0; i < p.w * p.h; i++) {
            blue[i] = places[i] == HEAD_PICTURE && share(colour(i), bands[5]) > 0.5f && next_to(i, [&](int at) { return sure[at] == CAP_PICTURE; });
        }
        for (bool more = true; more;) {
            more = false;
            for (int i = 0; i < p.w * p.h; i++) {
                if (!blue[i] && places[i] == HEAD_PICTURE && share(colour(i), bands[5]) > 0 && next_to(i, [&](int at) { return blue[at]; })) {
                    blue[i] = more = true;
                }
            }
        }
        const auto letter = [&](int i) { return blue[i]; };
        const auto cap = [&](int i) { return sure[i] == CAP_PICTURE || letter(i); };
        const auto shirt = [&](int i) { return sure[i] == SHIRT_PICTURE; };
        const auto overalls = [&](int i) { return out[i] == BODY_PICTURE && share(colour(i), bands[4]) > 0.5f; };
        const auto brim = [&](int i) { return places[i] == HEAD_PICTURE && saturation(colour(i)) < 0.15f && colour(i).c[0] > 160; };
        for (int i = 0; i < p.w * p.h; i++) {
            const int x = i % p.w;
            // Between two pixels of the cap, or between the cap and its white brim.
            const bool among = sure[i] == 0 && hue(colour(i)) >= 32 && places[i] == HEAD_PICTURE && ((x > 0 && x + 1 < p.w && cap(i - 1) && cap(i + 1))
                || (i >= p.w && i + p.w < p.w * p.h && ((cap(i - p.w) && cap(i + p.w)) || ((cap(i - p.w) || out[i - p.w] == LETTER_PICTURE) && next_to(i, brim)))));
            const bool by_letter = among || places[i] == HEAD_PICTURE && (letter(i) || next_to(i, letter));
            if (by_letter && !(sure[i] != 0 && saturation(colour(i)) > 0.8f)) {
                out[i] = LETTER_PICTURE;
            }
            else if (sure[i] != 0) {
                out[i] = sure[i];
            }
            else if (out[i] == HEAD_PICTURE && share(colour(i), bands[5]) > 0) {
                out[i] = 0;
            }
            else if (places[i] == BODY_PICTURE && saturation(colour(i)) > 0.35f && share(colour(i), bands[4]) < 0.9f && next_to(i, shirt) && next_to(i, overalls)) {
                out[i] = SEAM_PICTURE;
            }
        }
    }

    // A small spot in Peach's dress that is none of its pink is the dress all the same if there is nothing but dress round
    // it: a shine, too near white to have a hue, and the gold rim of a brooch the picture's edge cuts off. Round a shine the
    // pink is pale too, which it is not round a fingertip, and an arm under a sleeve is lighter than the gold.
    void dress_spots(const Part& p, const std::vector<uint16_t>& places, std::vector<uint16_t>& out, auto&& colour) {
        const int left = p.left, right = std::min(p.right, p.w), top = p.top, bottom = std::min(p.bottom, p.h);
        const auto of = [&](int i, int piece) {
            float most = 0;
            for (const Band& b : DRAWN[p.who]) {
                most = b.piece == piece ? std::max(most, share(colour(i), b)) : most;
            }
            return most > 0.5f;
        };
        std::vector<bool> seen(p.w * p.h);
        for (int start = 0; start < p.w * p.h; start++) {
            if (seen[start] || places[start] != BODY_PICTURE || of(start, DRESS)) {
                continue;
            }
            std::vector<int> spot = { start };
            seen[start] = true;
            bool within = true, shine = true, rim = true, cut = false;
            float pink = 0;
            int round = 0;
            for (size_t n = 0; n < spot.size(); n++) {
                const int x = spot[n] % p.w, y = spot[n] / p.w;
                const Rgb c = colour(spot[n]);
                const float hi = std::max({ c.c[0], c.c[1], c.c[2] }), lo = std::min({ c.c[0], c.c[1], c.c[2] });
                shine = shine && hi > 200 && lo > 0.7f * hi;
                rim = rim && hi < 235 && !of(spot[n], BROOCH);
                cut = cut || y == bottom - 1;
                for (const auto& [dx, dy] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
                    const int at = (y + dy) * p.w + x + dx;
                    if (x + dx < left || x + dx >= right || y + dy < top || y + dy >= bottom) {
                        continue;
                    }
                    if (of(at, DRESS)) {
                        const Rgb by = colour(at);
                        pink += 1 - std::min({ by.c[0], by.c[1], by.c[2] }) / std::max({ by.c[0], by.c[1], by.c[2] });
                        round++;
                        continue;
                    }
                    within = within && places[at] == BODY_PICTURE;
                    if (!seen[at]) {
                        seen[at] = true;
                        spot.push_back(at);
                    }
                }
            }
            if (within && ((shine && pink < 0.4f * round) || (rim && cut)) && 150 * (int)spot.size() <= p.w * p.h) {
                for (int i : spot) {
                    out[i] = DRESS_PICTURE;
                }
            }
        }
    }

    // The place each pixel of a part has, 0 for one that is nobody's clothes. The cap's and the shirt's are told apart by
    // the patches they are in: one that is mostly above the nose is a cap, however low a bowed head has it.
    std::vector<uint16_t> places_of(const Part& p, auto&& colour) {
        std::vector<uint16_t> places(p.w * p.h);
        const int left = p.left, right = std::min(p.right, p.w), top = p.top, bottom = std::min(p.bottom, p.h);
        for (int y = top; y < bottom; y++) {
            for (int x = left; x < right; x++) {
                places[y * p.w + x] = p.kind == character_files::FACE_ONLY ? FACE : p.kind == character_files::TIE_ONLY ? TIE_PICTURE
                    : y < p.nose ? HEAD_PICTURE : p.kind != character_files::HEAD_ONLY && (y >= p.chin || x < p.face_left
                    || x >= p.face_right) ? BODY_PICTURE : FACE_PICTURE;
            }
        }
        if (p.kind == character_files::FACE_ONLY && p.who == DK) {
            const std::vector<bool> lines = no_fur(p.w, p.h, DK, colour, [](int) { return false; });
            for (int i = 0; i < p.w * p.h; i++) {
                places[i] = lines[i] ? 0 : places[i];
            }
        }
        if (p.kind == character_files::FACE_ONLY || p.kind == character_files::TIE_ONLY) {
            return places;
        }
        const auto patch = [&](std::vector<int> group, std::vector<bool>& seen, auto&& of_it) {
            for (size_t n = 0; n < group.size(); n++) {
                const int x = group[n] % p.w, y = group[n] / p.w;
                for (const auto& [dx, dy] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
                    const int at = (y + dy) * p.w + x + dx;
                    if (x + dx >= 0 && x + dx < p.w && y + dy >= 0 && y + dy < p.h && !seen[at] && of_it(at)) {
                        seen[at] = true;
                        group.push_back(at);
                    }
                }
            }
            return group;
        };
        const bool man = p.who == MARIO || p.who == LUIGI || p.who == WARIO || p.who == WALUIGI;
        std::vector<uint16_t> out = places;
        struct Patch { std::vector<int> on; int high = 0, low = 0, full = 0, first = 1 << 30, last = 0, from = 1 << 30, to = 0; float bright = 0; };
        for (size_t n = 0; n < BANDS; n++) {
            const Band& band = DRAWN[p.who][n];
            const bool cap = man && band.piece == CAP, fur = p.who == DK && band.piece == FUR;
            if (band.piece < 0 || (band.places != BODY_PICTURE && !cap && !fur) || (man && band.piece == SHIRT) // a shirt is as the cap
                || (n > 0 && cap && DRAWN[p.who][n - 1].piece == CAP)) {                                // seen with the first
                continue;
            }
            const Band* shine = cap && DRAWN[p.who][n + 1].piece == CAP ? &DRAWN[p.who][n + 1] : nullptr;
            const auto part = [&](int i) { return std::max(share(colour(i), band), shine ? share(colour(i), *shine) : 0); };
            // The light on an ear of Wario's that touches his cap is as its shine, but not in the middle of its yellow.
            std::vector<bool> lit(p.w * p.h);
            if (p.who == WARIO && shine) {
                const auto full = [&](int i) { return share(colour(i), band) > 0.5f; };
                const auto pale = [&](int i) { return places[i] != 0 && !full(i) && share(colour(i), *shine) > 0.5f; };
                std::vector<bool> met(p.w * p.h);
                for (int start = 0; start < p.w * p.h; start++) {
                    if (met[start] || !pale(start)) {
                        continue;
                    }
                    met[start] = true;
                    const std::vector<int> group = patch({ start }, met, pale);
                    int round = 0, yellow = 0;
                    for (int i : group) {
                        for (const auto& [dx, dy] : { std::pair{ 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }) {
                            const int x = i % p.w + dx, y = i / p.w + dy;
                            if (x >= 0 && x < p.w && y >= 0 && y < p.h && !pale(y * p.w + x)) {
                                round++;
                                yellow += full(y * p.w + x);
                            }
                        }
                    }
                    for (int i : group) {
                        lit[i] = group.size() >= 8 && 4 * yellow < round;
                    }
                }
            }
            const auto cloth = [&](int i) { return places[i] != 0 && !lit[i] && part(i) > 0.5f; };
            std::vector<bool> seen(p.w * p.h);
            std::vector<Patch> patches;
            for (int start = 0; start < p.w * p.h; start++) {
                if (seen[start] || !cloth(start)) {
                    continue;
                }
                seen[start] = true;
                Patch q{ patch({ start }, seen, cloth) };
                for (int i : q.on) {
                    const Rgb c = colour(i);
                    q.high += i / p.w < p.nose;
                    q.low += places[i] == BODY_PICTURE;
                    q.full += share(c, band) > 0.5f;
                    q.first = std::min(q.first, i / p.w);
                    q.last = std::max(q.last, i / p.w);
                    q.from = std::min(q.from, i % p.w);
                    q.to = std::max(q.to, i % p.w);
                    q.bright = std::max(q.bright, std::max({ c.c[0], c.c[1], c.c[2] }));
                }
                patches.push_back(std::move(q));
            }
            const auto top_one = std::ranges::max_element(patches, {}, &Patch::high);
            std::vector<bool> placed(p.w * p.h);
            const auto by_letter = [&](const Patch& q) { // a piece of the cap beside its W, over the nose
                return q.high == (int)q.on.size() && std::ranges::any_of(q.on, [&](int i) {
                    for (int d = 0; d < 25; d++) {
                        const int x = i % p.w + d % 5 - 2, y = i / p.w + d / 5 - 2;
                        if (x >= left && x < right && y >= top && y < bottom && share(colour(y * p.w + x), DRAWN[WARIO][5]) > 0.5f) {
                            return true;
                        }
                    }
                    return false;
                });
            };
            for (const Patch& q : patches) {
                const int size = (int)q.on.size();
                // The cap itself, and what a letter or a hand cuts off it. A shine alone, below it,
                // is an ear's or a cheek's.
                const bool main = &q == &*top_one, of_it = main || 10 * size >= (int)top_one->on.size()
                    || (q.from >= top_one->from && q.to <= top_one->to && q.first >= top_one->first && q.last <= top_one->last)
                    || (p.who == WARIO && (by_letter(q) // his W is at the cap's very side in a picture of him from there
                        || (2 * q.full >= size && q.from <= top_one->to + 2 && q.to + 2 >= top_one->from && q.first >= top_one->first && q.last <= top_one->last)));
                const bool beside = 2 * (q.first + q.last) < top_one->first + 3 * top_one->last;
                // Wario's ears are speckled with what could be a scrap of it.
                const bool ear = p.who == WARIO && !main && !by_letter(q) && q.high > 0 && (2 * q.full < size || (size < 8 && q.last > top_one->last));
                // A shoulder can come up past his nose, but not to the cap.
                const bool shoulder = p.who == WARIO && !main && (q.high == 0 || q.first > top_one->last) && 100 * size >= p.w * p.h;
                const bool skin = ear || (2 * q.full < size && !(of_it && beside));
                // Donkey Kong's mouth is as red as his tie, and darker.
                const uint16_t place = band.piece == TIE ? (q.bright < 140 ? FACE_PICTURE : BODY_PICTURE)
                    : fur ? (200 * size < p.w * p.h ? 0 : HEAD_PICTURE) // nor is a shade of his bare hands fur
                    : cap && !skin && !shoulder && ((10 * q.high >= 6 * size && of_it) || (main && 5 * q.high >= size && 10 * q.last < 9 * p.h)) ? HEAD_PICTURE
                    : (10 * q.low >= 4 * size || shoulder || (q.last >= bottom - 2 && 10 * q.high < 6 * size)) && !skin && // a hand can hide the chin
                       p.kind != character_files::HEAD_ONLY ? BODY_PICTURE : 0;
                for (int i : q.on) {
                    for (int d = 0; place != 0 && d < 9; d++) { // and its edge
                        const int x = i % p.w + d % 3 - 1, y = i / p.w + d / 3 - 1, at = y * p.w + x;
                        if (x >= 0 && x < p.w && y >= 0 && y < p.h && places[at] != 0 && !lit[at] && (d == 4 || !cloth(at))) {
                            out[at] = place;
                            placed[at] = true;
                        }
                    }
                }
            }
            for (int i = 0; (cap || fur) && i < p.w * p.h; i++) {
                if (!placed[i] && part(i) > 0 && (shine || fur || places[i] != BODY_PICTURE)) {
                    out[i] = 0;
                }
            }
        }
        if (p.who == WARIO) {
            wario_edges(p, places, out, colour);
        }
        if (p.who == PEACH) {
            dress_spots(p, places, out, colour);
        }
        // Mario's M and Luigi's L keep their colour: what the outline of a white disc in the cap goes round.
        const auto white = [&](int i) {
            const Rgb c = colour(i);
            const float hi = std::max({ c.c[0], c.c[1], c.c[2] }), lo = std::min({ c.c[0], c.c[1], c.c[2] });
            return hi > 180 && lo > 0.5f * hi;
        };
        std::vector<bool> seen(p.w * p.h);
        for (int start = 0; (p.who == MARIO || p.who == LUIGI) && start < p.w * p.h; start++) {
            if (seen[start] || places[start] != HEAD_PICTURE || !white(start)) {
                continue;
            }
            // The white, whatever strokes cut it in pieces.
            std::vector<int> disc = { start };
            seen[start] = true;
            for (size_t n = 0; n < disc.size(); n++) {
                for (int d = 0; d < 25; d++) {
                    const int x = disc[n] % p.w + d % 5 - 2, y = disc[n] / p.w + d / 5 - 2, at = y * p.w + x;
                    if (x >= left && x < right && y >= top && y < bottom && !seen[at] && places[at] == HEAD_PICTURE && white(at)) {
                        seen[at] = true;
                        disc.push_back(at);
                    }
                }
            }
            // Its outline, `disc` in order of rows: left of no line from one corner to the next.
            std::ranges::sort(disc);
            const auto turn = [&](int a, int b, int c) {
                return (b % p.w - a % p.w) * (c / p.w - a / p.w) - (b / p.w - a / p.w) * (c % p.w - a % p.w);
            };
            std::vector<int> outline;
            for (int way = 0; way < 2; way++, std::ranges::reverse(disc)) {
                const size_t from = outline.size();
                for (int i : disc) {
                    while (outline.size() >= from + 2 && turn(outline[outline.size() - 2], outline.back(), i) >= 0) {
                        outline.pop_back();
                    }
                    outline.push_back(i);
                }
                outline.pop_back();
            }
            const auto inside = [&](int i) {
                for (size_t n = 0; n < outline.size(); n++) {
                    if (turn(outline[n], outline[(n + 1) % outline.size()], i) > 0) {
                        return false;
                    }
                }
                return outline.size() > 2;
            };
            // It is a disc in the cap if the cap is most of what is round it: an eye or a glove is not.
            int round = 0, cloth = 0;
            std::vector<int> letter;
            for (int i = 0; i < p.w * p.h; i++) {
                if (inside(i)) {
                    letter.push_back(i);
                    continue;
                }
                for (int d : { -1, 1, -p.w, p.w }) {
                    if (i + d >= 0 && i + d < p.w * p.h && inside(i + d)) {
                        const Rgb c = colour(i);
                        round++;
                        cloth += out[i] == HEAD_PICTURE && (share(c, DRAWN[p.who][0]) > 0.3f || std::max({ c.c[0], c.c[1], c.c[2] }) < 130);
                        break;
                    }
                }
            }
            for (int i : letter) {
                out[i] = 3 * cloth >= 2 * round && 4 * letter.size() < places.size() ? 0 : out[i];
            }
        }
        // What it is before, of the plain colour the picture's sides have most of.
        if (p.kind == character_files::ON_DISC) {
            std::vector<std::pair<Rgb, int>> colours;
            const auto side = [&](int i) { return i % p.w < p.w / 8 || i % p.w >= p.w - p.w / 8; };
            for (int i = 0; i < p.w * p.h; i++) {
                const Rgb c = colour(i);
                const float hi = std::max({ c.c[0], c.c[1], c.c[2] }), lo = std::min({ c.c[0], c.c[1], c.c[2] });
                if (!side(i) || hi < 60 || lo > 0.7f * hi) {
                    continue;
                }
                const auto same = std::find_if(colours.begin(), colours.end(), [&](const auto& s) { return s.first == c; });
                same == colours.end() ? (void)colours.push_back({ c, 1 }) : (void)same->second++;
            }
            const auto disc = std::ranges::max_element(colours, {}, [](const auto& c) { return c.second; });
            std::vector<bool> on(p.w * p.h);
            const auto plain = [&](int i) { // or the shade next to it, which it is speckled with
                const Rgb c = colour(i);
                float apart = 0;
                for (int k = 0; k < 3; k++) {
                    apart = std::max(apart, std::abs(c.c[k] - disc->first.c[k]));
                }
                return apart <= 17;
            };
            for (int i = 0; disc != colours.end() && i < p.w * p.h; i++) {
                if (side(i) && !on[i] && colour(i) == disc->first) {
                    on[i] = true;
                    patch({ i }, on, plain);
                }
            }
            for (int i = 0; i < p.w * p.h; i++) {
                out[i] = on[i] ? 0 : out[i];
            }
        }
        return out;
    }

    // The parts' characters in their looks.
    bool picture(std::span<uint8_t> f, const std::vector<Part>& parts, const Looks& looks) {
        const auto look = [&](int who) -> const Look& { return *looks[who]; };
        const int bits = f[0x19], count = f[0x1A] == 0 ? 256 : f[0x1A];
        const size_t palette = u32(f, 0xC);
        if (bits != 4 && bits != 8 && bits != 16) {
            return false;
        }
        // All the parts' pixels, from the first's to the palette (or the file's end), and each one's place.
        size_t start = f.size(), end = 0;
        for (const Part& p : parts) {
            start = std::min(start, p.at);
            end = std::max(end, p.at + (size_t)p.w * p.h * bits / 8);
        }
        if (start >= end || end > f.size()) {
            return false;
        }
        if (bits != 16 && palette > start) { // the other frames share the palette, so all of them are seen to
            for (int i = 0, frames = u16(f, 0x10); frames > 1 && i < frames && 0x20 + 12 * (size_t)i + 4 <= f.size(); i++) {
                const size_t at = u32(f, 0x20 + 12 * i);
                start = at >= 0x20 ? std::min(start, at) : start;
            }
            end = std::max(end, std::min(palette, f.size()));
        }
        const size_t pixels = (end - start) * 8 / bits;
        struct Mine { int8_t who = -1; uint16_t place = 0; };
        std::vector<Mine> mine(pixels);
        const std::span<uint8_t> ink = f.subspan(start, end - start);
        const auto colour = [&](size_t i) {
            if (bits == 16) {
                return Rgba16::read(&ink[2 * i]);
            }
            const size_t entry = palette + 2 * (size_t)Pixels{ ink, bits }.get(i);
            return entry + 2 <= f.size() && (f[entry + 1] & 1) != 0 ? Rgba16::read(&f[entry]) : Rgb{}; // a clear one is black
        };
        for (const Part& p : parts) {
            const size_t from = (p.at - start) * 8 / bits;
            const auto here = [&](int i) { return colour(from + i); };
            const std::vector<uint16_t> places = places_of(p, here);
            for (int i = 0; i < p.w * p.h; i++) {
                if (places[i] != 0) {
                    mine[from + i] = { (int8_t)p.who, places[i] };
                }
            }
        }
        // A face's texture, a blink's, is of the model whose face it is put on.
        const auto turn = [&](const Rgb& c, size_t i) {
            const Mine m = i < mine.size() ? mine[i] : Mine{};
            if (m.place == LETTER_PICTURE) {
                return lettered(c, DRAWN[m.who], look(m.who));
            }
            if (m.place == SEAM_PICTURE) {
                return seamed(c, DRAWN[m.who], look(m.who));
            }
            if (m.place == DRESS_PICTURE) {
                return surely(c, DRAWN[m.who], look(m.who), DRESS);
            }
            if (m.place == CAP_PICTURE || m.place == SHIRT_PICTURE) {
                return surely(c, DRAWN[m.who], look(m.who), m.place == CAP_PICTURE ? CAP : SHIRT);
            }
            return m.who < 0 ? c : worn(c, (m.place == FACE ? WEARS : DRAWN)[m.who], look(m.who), m.place);
        };
        if (bits == 16) {
            for (size_t i = 0; i < pixels; i++) {
                Rgba16::write(&ink[2 * i], turn(Rgba16::read(&ink[2 * i]), i));
            }
            return true;
        }
        Pixels all[] = { { ink, bits } };
        return palette < f.size() && recolour_pixels<Rgba16>(all, f.subspan(palette), count,
            [&](const Rgb& c, size_t, size_t i) { return turn(c, i); });
    }
}

// Whether a model is a drawing of a character on a card, as a map view and some minigames have, by its texture's name. Not
// those in one of MP2's costumes (w1_ to w5_), whose clothes are the costume's.
static bool drawing(std::span<const uint8_t> form) {
    for (size_t at = 12; at + 8 <= form.size();) {
        const size_t size = u32(form, at + 4), data = at + 8;
        if (size > form.size() - data) {
            break;
        }
        const std::span<const uint8_t> strings = form.subspan(data, size);
        const size_t count = u32(form, at) == STRG && size >= 2 ? u16(strings, 0) : 0;
        for (size_t i = 0, p = 2 + count; i < count && 2 + i < size && p + strings[2 + i] <= size; i++) {
            const std::string_view name((const char*)strings.data() + p, strings[2 + i]);
            p += name.size();
            if (!name.ends_with("_DEF")) {
                continue;
            }
            const bool card = name.size() == 11 && name[0] == 'c' && name[4] == 'b'; // c<number>b_<texture>
            if (card || std::ranges::any_of(std::to_array<std::string_view>({ "ic_", "n_", "kuppa_", "111_", "mato_", "m227_K" }), [&](std::string_view what) { return name.starts_with(what); })) {
                return true;
            }
        }
        at = data + size + (size & 1);
    }
    return false;
}

bool combined_character_recolour(std::span<uint8_t> file, const int (&colours)[8], const int (&outfits)[8]) {
    static_assert(OWN == COMBINED_OUTFIT_OWN);
    if (file.size() < 0x20) {
        return false;
    }
    const bool form = memcmp(file.data(), "FORM", 4) == 0;
    const bool dressed = std::ranges::any_of(outfits, [](int outfit) { return outfit >= 0; }) && (!form || drawing(file));
    std::array<Look, 8> outfit;
    Looks looks{};
    bool any = false;
    for (int c = 0; c < 8; c++) {
        if (c == YOSHI) {
            continue;
        }
        if (dressed && outfits[c] >= 0) {
            const std::array<uint32_t, 3> wears = combined_outfit_colours(c, outfits[c]);
            // Peach's third is her sleeves, of which a picture has none of their own.
            outfit[c] = { wears[0], wears[1], c == PEACH || c == DAISY || c == DK ? OWN : wears[2], OWN, OWN };
            looks[c] = &outfit[c];
        }
        else if (colours[c] >= 0 && colours[c] < COMBINED_CHARACTER_COLOURS) {
            looks[c] = &LOOKS[c][colours[c]];
        }
        any = any || looks[c] != nullptr;
    }
    const auto yoshi = [&] {
        if (dressed && outfits[YOSHI] >= 0) {
            const std::array<uint32_t, 3> wears = combined_outfit_colours(YOSHI, outfits[YOSHI]);
            return combined_yoshi_repaint(file, wears[0], wears[1]);
        }
        return combined_yoshi_recolour(file, colours[YOSHI]);
    };
    if (form) {
        const bool his = yoshi();
        return (any && model(file, looks)) || his;
    }
    if (u32(file, 0) != 0x20) {
        return false;
    }
    // What is whose first: a picture of several is known by what it was.
    const std::vector<Part> parts = any ? parts_of(file, looks) : std::vector<Part>{};
    const bool his = yoshi();
    return (!parts.empty() && picture(file, parts, looks)) || his;
}

int combined_select_portrait(std::span<const uint8_t> file) {
    // The eight's two each, 13/36 to 13/3D and 14/14 to 14/1B in MP3's file system, in its order.
    static constexpr struct { uint32_t size, hash; } PORTRAITS[2][8] = {
        { { 0x5A8, 0x5CF80FA1 }, { 0x596, 0xA196684F }, { 0x5D6, 0x648AA073 }, { 0x540, 0x3A0E196C },
            { 0x606, 0xF467CAD4 }, { 0x578, 0xA00A470A }, { 0x5C6, 0x6747194E }, { 0x5D0, 0x686514D3 } },
        { { 0x5C6, 0x35C7535F }, { 0x5A0, 0x7E7ABB1D }, { 0x5E2, 0x0052FF20 }, { 0x52E, 0xC25B510F },
            { 0x608, 0x4EF5758D }, { 0x58E, 0x62CE8D36 }, { 0x5CC, 0xA15E6678 }, { 0x5E6, 0xF6C100C4 } },
    };
    uint32_t h = 0;
    for (const auto& portraits : PORTRAITS) {
        for (int who = 0; who < 8; who++) {
            if (portraits[who].size == file.size() && portraits[who].hash == (h = h != 0 ? h : hash(file))) {
                return who;
            }
        }
    }
    return -1;
}

// Whether the scene MP3 is in is a party's or the Mini-Game Room's from Party Mode, not Duel or Story Mode's: by its play
// mode and where it came from, or by what the character select is for, which sets that only once it is done. And whether it
// is the select's. While MP1 or MP2 runs, MP3's RDRAM is parked, and its scene is the one theirs is for.
static bool of_party(uint8_t* rdram, bool& select) {
    constexpr gpr OVERLAY = (gpr)(int32_t)0x800CE200, FOR = (gpr)(int32_t)0x8011A938, PLAY_MODE = (gpr)(int32_t)0x800CD058;
    constexpr int32_t SETUP = 0x78;
    uint8_t* parked = combined_mp3_parked();
    rdram = parked != nullptr ? parked : rdram;
    select = parked == nullptr && MEM_W(0, OVERLAY) == SETUP;
    return combined_mp3_in_room(rdram) || (select ? MEM_H(0, FOR) == 0 : (MEM_B(0, PLAY_MODE) & 6) == 0);
}

// combined_character_file(file, size): a file a game has just unpacked, in its RDRAM.
extern "C" void combined_character_file(uint8_t* rdram, recomp_context* ctx) {
    int colours[8], outfits[8];
    bool any = false, select = false;
    const bool party = of_party(rdram, select);
    select = select && party;
    for (int c = 0; c < 8; c++) {
        colours[c] = combined_bank::colour(c, party);
        const int shown = combined_bank::shown_outfit(c);
        outfits[c] = shown >= 0 ? shown : party ? combined_outfit_on(c) : -1;
        any = any || colours[c] >= 0 || outfits[c] >= 0 || (select && combined_bank::outfit(c) >= 0);
    }
    const uint32_t at = (uint32_t)ctx->r4 & 0x1FFFFFFF, size = (uint32_t)ctx->r5;
    constexpr uint32_t RDRAM = 0x800000;
    if (!any || at >= RDRAM || size < 0x20 || size > RDRAM - at) {
        return;
    }
    const auto byte = [&](uint32_t i) -> uint8_t& { return rdram[(at + i) ^ 3]; };
    const uint32_t kind = (uint32_t)byte(0) << 24 | byte(1) << 16 | byte(2) << 8 | byte(3);
    if (kind != 0x464F524D && kind != 0x20) { // "FORM", a picture
        return;
    }
    std::vector<uint8_t> file(size);
    for (uint32_t i = 0; i < size; i++) {
        file[i] = byte(i);
    }
    const std::vector<uint8_t> was = file;
    // The select's portraits show the outfit before anybody is dressed in it.
    if (const int who = select ? combined_select_portrait(file) : -1; who >= 0) {
        outfits[who] = combined_bank::outfit(who);
    }
    if (!combined_character_recolour(file, colours, outfits)) {
        return;
    }
    for (uint32_t i = 0; i < size; i++) {
        if (file[i] != was[i]) {
            byte(i) = file[i];
        }
    }
}
