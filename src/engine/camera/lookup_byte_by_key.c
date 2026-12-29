#include "common.h"
#include "engine/camera.h"
#include "engine/util.h"

/* map_fullwidth_character_to_glyph_byte adds these ASCII bases to range indexes. */
enum GlyphAsciiBase {
    GLYPH_ASCII_ZERO = 0x30, /* Map the first fullwidth character in the range to ASCII 0 */
    GLYPH_ASCII_UPPER_A = 0x41, /* Map the first fullwidth character in the range to ASCII A */
    GLYPH_ASCII_LOWER_A = 0x61, /* Map the first fullwidth character in the range to ASCII a */
};

/* Converts fullwidth alphanumerics to ASCII, delegating other character codes. */
u8 map_fullwidth_character_to_glyph_byte(s32 char_code)
{
    s32 code;
    s32 letter_code;
    s32 range_index;
    s32 output_char;

    if (char_code & 1) {
        code = char_code;
    } else {
        code = char_code;
    }

    if (code & 2) {
        range_index = code + 0x7DB1;
        char_code = code;
    } else {
        range_index = code + 0x7DB1;
        char_code = code;
    }
    if ((u32)(range_index & 0xFFFF) < 10) {
        output_char = range_index + GLYPH_ASCII_ZERO;
        return output_char & 0xFF;
    }

    if (code & 4) {
        letter_code = code;
    } else {
        letter_code = code;
    }
    if (letter_code & 8) {
        range_index = letter_code + 0x7DA0;
    } else {
        range_index = letter_code + 0x7DA0;
    }
    if ((u32)(range_index & 0xFFFF) < 26) {
        output_char = range_index + GLYPH_ASCII_UPPER_A;
        return output_char & 0xFF;
    }

    letter_code += 0x7D7F;
    if ((u32)(letter_code & 0xFFFF) < 26) {
        output_char = letter_code + GLYPH_ASCII_LOWER_A;
    } else {
        output_char = lookup_resident_byte_by_key(char_code & 0xFFFF);
    }

    return output_char & 0xFF;
}
