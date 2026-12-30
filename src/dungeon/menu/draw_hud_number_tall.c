#include "common.h"
#include "dungeon/menu.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "dungeon/data.h"

/* Draws the first formatted number with 4-by-16 HUD glyphs and mode-dependent padding. */
void draw_hud_number_tall(s32 first_number, s32 second_number, u16 width, s16 dest_x, u16 dest_y, s16 mode) {
    RECT glyph;
    char first_buf[16];
    char second_buf[16];
    char *char_ptr;

    char_ptr = first_buf;
    format_reversed_decimal_space_padded(first_number, width, first_buf);
    format_reversed_decimal_space_padded(second_number, width, second_buf);
    for (; *char_ptr != 0; char_ptr++, dest_x -= 4) {
        u8 character;

        if (mode != HUD_NUMBER_PAD_SEPARATE &&
            (numeric_character_flags[character = *char_ptr] & CHARACTER_IS_DIGIT) == 0) {
            glyph.x = 448;
        } else if (mode != HUD_NUMBER_PAD_SEPARATE ||
                   (numeric_character_flags[character = *char_ptr] & CHARACTER_IS_DIGIT) != 0) {
            glyph.x = (character << 2) + 256;
        } else {
            glyph.x = 492;
        }
        glyph.y = 432;
        glyph.w = 4;
        glyph.h = 16;
        MoveImage(&glyph, dest_x, (s16)dest_y);
    }
}
