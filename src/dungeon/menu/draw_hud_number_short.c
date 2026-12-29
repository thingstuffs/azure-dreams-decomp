#include "common.h"
#include "dungeon/menu.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "dungeon/data.h"

/* Draws the first formatted number with 4-by-8 HUD glyphs and mode-dependent padding. */
void draw_hud_number_short(s32 first_number, s32 second_number, u16 width, s16 dest_x, u16 dest_y, s16 mode)
{
    RECT record;
    char first_buf[16];
    char second_buf[16];
    char *cursor;

    cursor = first_buf;
    format_reversed_decimal_space_padded(first_number, width, first_buf);
    format_reversed_decimal_space_padded(second_number, width, second_buf);
    for (; *cursor != 0; cursor++, dest_x -= 4) {
        s32 glyph_u;
        u8 char_code;

        if (mode != HUD_NUMBER_PAD_SEPARATE &&
            (numeric_character_flags[char_code = *cursor] & CHARACTER_IS_DIGIT) == 0) {
            glyph_u = 0x1C0;
            record.x = glyph_u;
        } else if (mode != HUD_NUMBER_PAD_SEPARATE ||
                   (numeric_character_flags[char_code = *cursor] & CHARACTER_IS_DIGIT) != 0) {
            glyph_u = (char_code << 2) + 0x100;
            record.x = glyph_u;
        } else {
            glyph_u = 0x1E8;
            record.x = glyph_u;
        }
        record.y = 0x1C0;
        record.w = 4;
        record.h = 8;
        MoveImage(&record, dest_x, (s16)dest_y);
    }
}
