#include "common.h"
#include "engine/text.h"

/* Replaces the digits of a string by the small ones and returns the string. */
char *remap_flagged_string_bytes(char *string) {
    u8 *cursor = string;
    u8 *char_flags;
    u8 character;

    if (*string == 0) {
        return string;
    }
    char_flags = glyph_code_flags;
    do {
        character = *cursor;
        if (char_flags[character] & GLYPH_DIGIT) {
            *cursor = character + (GLYPH_SMALL_DIGITS - '0');
        }
        cursor++;
    } while (*cursor != 0);
    return string;
}
