#pragma once
#include <cstddef>
#include <cstdint>

// The files of the three games that are Yoshi's without his name in them, by their size and a hash (FNV-1a) of their
// contents once unpacked: a file two games share is here once, and one of another release's isn't known and stays green.
namespace yoshi_files {
    constexpr uint16_t NO_REDS = 0xFFFF;

    // A picture that shows him and no other character. `reds_from`: the row from which its reds are his shoes, and not
    // his tongue. `thing`: a thing in his colour (its greens go further from his skin's). Left to bottom:
    // the part of it that is his, where others are in it too.
    struct Picture { uint32_t size, hash; uint16_t reds_from; bool thing; uint16_t left, top, right, bottom; };
    constexpr Picture PICTURES[] = {
        { 0x00485, 0xE93813F4, NO_REDS, false, 0, 0, 0, 0 }, // MP1 03/A0
        { 0x00285, 0xF7B71890, NO_REDS, false, 0, 0, 0, 0 }, // MP1 03/A1
        { 0x00452, 0x1D936928, NO_REDS, false, 0, 0, 0, 0 }, // MP1 03/A2
        { 0x004F5, 0xBB6F5ACB, NO_REDS, false, 0, 0, 0, 0 }, // MP1 0A/3A, MP2 0A/30
        { 0x001C6, 0xC797EAE8, NO_REDS, false, 0, 0, 0, 0 }, // MP1 0A/10F, MP2 0A/B8, MP3 13/258
        { 0x00E21, 0x915FCFBD, NO_REDS, false, 0, 0, 0, 0 }, // MP1 0A/186
        { 0x01186, 0x119A3EB6, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1E5
        { 0x0117C, 0x3191EE7A, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1E6
        { 0x0117A, 0x993E7FF4, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1E7
        { 0x01188, 0x244C126F, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1E8
        { 0x01186, 0x3E6410C7, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1E9
        { 0x01196, 0xB6917701, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1EA
        { 0x011A4, 0x573BAA67, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1EB
        { 0x0119C, 0x5760296C, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1EC
        { 0x01198, 0xF55C2E5B, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1ED
        { 0x0119E, 0x2B7A854F, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1EE
        { 0x0119A, 0x03C1BF88, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1EF
        { 0x0119C, 0xA303C044, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F0
        { 0x01198, 0x2807148C, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F1
        { 0x0119A, 0x79D129D7, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F2
        { 0x0119C, 0xEF46A95F, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F3
        { 0x011A2, 0xCBC4DB6C, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F4
        { 0x011A8, 0x029AE9BF, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F5
        { 0x011AC, 0x14E7D885, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F6
        { 0x011A6, 0x350470D5, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F7
        { 0x011A2, 0x8EEC7311, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F8
        { 0x011A0, 0x80AD8916, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1F9
        { 0x01196, 0x132ACA59, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1FA
        { 0x0119A, 0x6A43BE8B, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/1FB, MP1 10/1FC, MP1 10/1FD, MP1 10/1FE ...
        { 0x011AA, 0x86ECF4BA, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/201
        { 0x011C4, 0x6B44C315, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/202
        { 0x011C6, 0x7B61417E, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/203
        { 0x011CA, 0x9ACCDA60, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/204
        { 0x011BA, 0xF00A9E95, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/205
        { 0x011C4, 0x368A3AFA, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/206
        { 0x011C6, 0x6045AB97, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/207
        { 0x011CE, 0x7351EB73, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/208
        { 0x011CE, 0xAC159DD3, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/209
        { 0x011D0, 0xA046CC33, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/20A
        { 0x01188, 0x57A6F1D8, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/20B
        { 0x01184, 0x85EB9790, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/20C
        { 0x0117E, 0x90066CD1, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/20D
        { 0x01176, 0xF8D8F572, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/20E
        { 0x0118A, 0xAF3874F8, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/20F
        { 0x0119C, 0xB3989F5E, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/210
        { 0x011A0, 0xEC07F534, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/211
        { 0x01198, 0xF682AE1A, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/212
        { 0x0119C, 0xF197ABF0, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/213
        { 0x01194, 0x80005C0A, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/214
        { 0x0118A, 0xC4CD0D29, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/215
        { 0x01198, 0x7C976DED, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/216
        { 0x0118E, 0xF506B2A9, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/217
        { 0x0119E, 0xAAABF8E5, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/218, MP1 10/219, MP1 10/21A, MP1 10/21B ...
        { 0x01196, 0x93B79BB5, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/220
        { 0x011A6, 0xF6C80D97, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/221
        { 0x011B2, 0xB015986A, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/222
        { 0x011AC, 0x82D681CF, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/223
        { 0x011AC, 0xD4FCD8EB, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/224
        { 0x011B0, 0x3130EEBF, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/225
        { 0x011B4, 0xCC61CE50, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/226
        { 0x011BA, 0xB4FACC2A, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/227
        { 0x011AC, 0xB7DD57F0, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/228
        { 0x011B4, 0x7E6030FB, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/229, MP1 10/22A
        { 0x011B4, 0x1D92D627, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/22B
        { 0x011B2, 0xA96D6E4C, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/22C
        { 0x011B2, 0x00F53F08, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/22D
        { 0x011AC, 0x46CD694D, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/22E
        { 0x011B2, 0xDC920E59, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/22F
        { 0x011BA, 0x6C9AC1A2, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/230
        { 0x011B2, 0xF161FF6D, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/231
        { 0x011B0, 0x9DEB7C1A, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/232
        { 0x011BE, 0xE86B46B2, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/233
        { 0x011AE, 0x25965BF9, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/234
        { 0x011C2, 0xDE6BE300, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/235
        { 0x011C0, 0xCB07E2BB, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/236
        { 0x011C2, 0x996802E7, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/237
        { 0x011BE, 0xE1F643B2, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/238
        { 0x011BE, 0x86E5EC57, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/239
        { 0x011B8, 0x8F6701F1, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/23A
        { 0x011A8, 0x7F812D47, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/23B
        { 0x011A8, 0xA3FEDAD2, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/23C
        { 0x0119C, 0x248642FE, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/23D
        { 0x011A4, 0xA32AE824, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/23E
        { 0x011A2, 0xB5EED1CC, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/23F
        { 0x011A6, 0x2A5C3EFC, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/240
        { 0x011A6, 0x75DEA635, NO_REDS, false, 0, 0, 0, 0 }, // MP1 10/241
        { 0x000E3, 0x40DC1F77, NO_REDS, false, 0, 0, 0, 0 }, // MP1 30/33
        { 0x00218, 0x91B7BA16, NO_REDS, false, 0, 0, 0, 0 }, // MP1 3A/1E
        { 0x000CC, 0xD1DC94A9, NO_REDS, false, 0, 0, 0, 0 }, // MP1 43/12, MP2 26/0A, MP2 2A/0E
        { 0x00697, 0xA3EFD505, NO_REDS, true, 0, 0, 0, 0 }, // MP1 20/08, MP2 00/89, MP2 31/39
        { 0x0024D, 0x7C848C82, NO_REDS, false, 0, 0, 0, 0 }, // MP1 0B/17
        { 0x00269, 0x61EA41D4, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/DE, MP3 04/A3
        { 0x018BD, 0xB7BC597A, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/DF, MP3 04/A4
        { 0x00844, 0x2D871E21, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E0, MP3 04/A5
        { 0x00844, 0xFFE3B3EE, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E1, MP3 04/A6
        { 0x00844, 0x70B7F312, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E2, MP3 04/A7
        { 0x00844, 0xFD8A66B6, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E3
        { 0x0083E, 0x32C7C044, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E4
        { 0x0083E, 0x65E60E10, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E5
        { 0x0083C, 0x28E8D82A, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E6, MP3 04/A8
        { 0x0083E, 0x43A1563F, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E7
        { 0x0084C, 0x4DB72A59, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E8
        { 0x00844, 0x5B0423E8, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/E9, MP2 04/EA, MP3 04/A9, MP3 04/AA
        { 0x018BD, 0xFF601C04, NO_REDS, false, 0, 0, 0, 0 }, // MP2 04/EB, MP3 04/AB
        { 0x0029A, 0x6C1B239E, NO_REDS, true, 0, 0, 0, 0 }, // MP2 09/44
        { 0x00E40, 0x3827821D, NO_REDS, true, 0, 0, 0, 0 }, // MP2 09/97
        { 0x0186B, 0xD1BDFF96, NO_REDS, false, 0, 0, 0, 0 }, // MP2 0A/112
        { 0x011EA, 0x45EAE9C0, NO_REDS, false, 0, 0, 0, 0 }, // MP2 0A/16E
        { 0x000EE, 0x89F1DF64, NO_REDS, false, 0, 0, 0, 0 }, // MP2 0A/1CD
        { 0x018BD, 0x4EBCE68D, NO_REDS, false, 0, 0, 0, 0 }, // MP2 0E/58
        { 0x018BD, 0xED4E62D7, NO_REDS, false, 0, 0, 0, 0 }, // MP2 0E/59
        { 0x018BD, 0x2651F846, NO_REDS, false, 0, 0, 0, 0 }, // MP2 0F/23
        { 0x018BD, 0x032012B7, NO_REDS, false, 0, 0, 0, 0 }, // MP2 23/1C
        { 0x018BD, 0xF5210934, NO_REDS, false, 0, 0, 0, 0 }, // MP2 23/1D
        { 0x018BD, 0x5D7E7B72, NO_REDS, false, 0, 0, 0, 0 }, // MP2 23/1E
        { 0x000D6, 0x8FB97152, NO_REDS, false, 0, 0, 0, 0 }, // MP2 29/10
        { 0x0024A, 0x4600826C, NO_REDS, true, 0, 0, 0, 0 }, // MP2 19/10
        { 0x0084A, 0xB009976C, NO_REDS, true, 0, 0, 0, 0 }, // MP2 1A/09
        { 0x00244, 0xD2031285, NO_REDS, true, 0, 0, 0, 0 }, // MP2 35/13
        { 0x0023A, 0x996CBEF2, NO_REDS, true, 0, 0, 0, 0 }, // MP2 35/19
        { 0x000B8, 0x6400B902, NO_REDS, true, 0, 0, 0, 0 }, // MP2 35/1F
        { 0x0030A, 0x711B5B80, NO_REDS, false, 0, 0, 0, 0 }, // MP3 12/30
        { 0x00540, 0x3A0E196C, NO_REDS, false, 0, 0, 0, 0 }, // MP3 13/39
        { 0x003F2, 0x7439E73A, NO_REDS, false, 0, 0, 0, 0 }, // MP3 13/DC
        { 0x00FE4, 0x577333FB, NO_REDS, false, 0, 0, 0, 0 }, // MP3 13/10A
        { 0x0052E, 0xC25B510F, NO_REDS, false, 0, 0, 0, 0 }, // MP3 14/17
        { 0x00720, 0x401EBF81, NO_REDS, false, 0, 0, 0, 0 }, // MP3 15/07
        { 0x000CC, 0x7651D911, NO_REDS, false, 0, 0, 0, 0 }, // MP3 21/03
        { 0x000EE, 0x3AA05915, NO_REDS, false, 0, 0, 0, 0 }, // MP3 21/0B
        { 0x00914, 0x0529A809, NO_REDS, false, 0, 0, 0, 0 }, // MP3 21/13
        { 0x00699, 0x1D65E727, NO_REDS, false, 0, 0, 0, 0 }, // MP3 00/6D
        { 0x00B98, 0x5FAA3EF2, NO_REDS, false, 0, 0, 0, 0 }, // MP3 40/08
        { 0x0036C, 0x08B234A2, NO_REDS, false, 0, 0, 0, 0 }, // MP3 3E/08
        { 0x0013A, 0x8685D61C, NO_REDS, false, 0, 0, 0, 0 }, // MP3 3E/12
        { 0x03308, 0x9B829A19, NO_REDS, false, 11, 51, 43, 83 }, // MP3 14/5D
    };

    // A picture with a frame of each character: `count` frames of his from `first`, and the hash of the first one's pixels
    // and its likeness (character_files.h's Strip).
    struct Strip { uint16_t frames, width, height; uint8_t first, count; uint32_t hash; bool reds; uint64_t like = 0; };
    constexpr Strip STRIPS[] = {
        { 6, 48, 48, 3, 1, 0x1DEA23CE, false }, // MP1 08/0E
        { 24, 32, 32, 9, 3, 0x3CA08565, false, 0xB0B8BCAC6C6CBC98 }, // MP3 18/08
        { 8, 32, 32, 3, 1, 0x3CCC7E76, false, 0xE0D8A4989DC8F1E0 }, // MP3 1C/02
        { 8, 18, 18, 3, 1, 0xA1988E4E, false, 0x88AC8C9C8CCCAC88 }, // MP3 1F/04
        { 9, 32, 32, 3, 1, 0xFC3478F0, false, 0x0C0C3C1E1E4E361E }, // MP3 4D/10
        { 7, 32, 32, 3, 1, 0x1FBE7D0C, false }, // MP2 44/02
        { 7, 32, 32, 3, 1, 0x09559A39, false }, // MP1 13/04
        { 7, 32, 32, 6, 1, 0x3C7D0E27, false }, // MP1 08/00
    };

    // Things of his: his car, his balloon.
    struct Model { uint32_t size, hash; };
    constexpr Model MODELS[] = {
        { 0x085EC, 0xE5BA9D25 }, // MP1 36/05, MP2 20/05
        { 0x0778E, 0xA7C578AB }, // MP1 39/03
        { 0x01A96, 0xF492EADA }, // MP2 1E/0E
        { 0x01182, 0x003091F3 }, // MP2 1E/15
        { 0x0279E, 0x6C546C88 }, // MP2 27/03
        { 0x00D48, 0x54C3ED5E }, // MP2 32/0F
        { 0x0212C, 0xBA8F92CE }, // MP2 40/03
        { 0x00C82, 0xDD3140EB }, // MP2 41/24
        { 0x0180C, 0x48D0EB5D }, // MP2 42/03
        { 0x0072C, 0xF96768C7 }, // MP2 4A/21
        { 0x0072C, 0x3DCAA9DA }, // MP2 4A/2D
        { 0x018FA, 0x39BE5D5F }, // MP2 4C/06
    };
}
