#include "common.h"

#include "engine/text.h"
#include "sdk/libgpu.h"

#include "sdk/libgpu_types.h"

/* The first tile of each run of characters in the font. */
enum FontTile {
    FONT_TILE_SPACE = 0, /* Copy the blank tile for the double-byte space 0x8140 and advance the pen */
    FONT_TILE_MINUS = 0xD, /* Copy the minus glyph for character 0x817C from tile 13 */
    FONT_TILE_PERIOD = 0xE, /* Copy the period glyph for character 0x8144 from tile 14 */
    FONT_TILE_DIGIT_ZERO = 16, /* Start the ten digit tiles at 16 for the double-byte digits zero through nine */
    FONT_TILE_UPPER_A = 33, /* Start the 26 uppercase letter tiles at 33 for double-byte A through Z */
    FONT_TILE_LOWER_A = 65, /* Start the 26 lowercase letter tiles at 65 for double-byte a through z */
};

/* The first Shift-JIS code of each run that the font has. */
enum SjisCode {
    SJIS_SPACE = 0x8140, /* Copy font tile zero for a fullwidth space and advance the pen */
    SJIS_PERIOD = 0x8144, /* Copy font tile 14 for the fullwidth period */
    SJIS_MINUS = 0x817C, /* Copy font tile 13 for the fullwidth minus sign */
    SJIS_DIGIT_ZERO = 0x824F, /* The ten fullwidth digits start at zero and map to font tiles 16 through 25 */
    SJIS_UPPER_A = 0x8260, /* Fullwidth capital A begins the uppercase range mapped to font tiles 33 through 58 */
    SJIS_LOWER_A = 0x8281, /* Fullwidth lowercase a begins the range mapped to font tiles 65 through 90 */
};

/* The VRAM copy and pen advance in draw_double_byte_text use the same tile width. */
enum FontTileWidth {
    FONT_TILE_WORD_WIDTH = 3, /* Copy and advance by the tile width in VRAM halfwords */
};

/* Copies font tiles in VRAM to write a two byte text at the given place; it draws no more after an unsupported
 * character. */
void draw_double_byte_text(u8 *text, s16 start_x, s16 start_y)
{
    RECT rect;
    u32 tile_buf[0x20];
    s32 draw_enabled;
    s32 glyph_code;
    u16 tile_index;
    u8 *cursor;
    s16 pen_x;
    s16 dest_y;
    s32 code_u16;
    u16 lead_byte;
    s16 draw_tile;

    cursor = text;
    pen_x = start_x;
    dest_y = start_y;
    draw_enabled = 1;
    if ((*cursor) != 0) {
        do {
            lead_byte = cursor[0];
            lead_byte <<= 8;
            glyph_code = cursor[1];
            glyph_code |= lead_byte;
            tile_index = glyph_code;
            code_u16 = tile_index;
            cursor += TEXT_CELL_BYTES;
            if (code_u16 == SJIS_SPACE) {
                tile_index = FONT_TILE_SPACE;
            } else if (((u32)((glyph_code - SJIS_UPPER_A) & 0xFFFF)) < 0x1AU) {
                tile_index = glyph_code - SJIS_UPPER_A + FONT_TILE_UPPER_A;
            } else if (((u32)((glyph_code - SJIS_LOWER_A) & 0xFFFF)) < 0x1AU) {
                tile_index = glyph_code - SJIS_LOWER_A + FONT_TILE_LOWER_A;
            } else if (((u32)((glyph_code - SJIS_DIGIT_ZERO) & 0xFFFF)) < 0xAU) {
                tile_index = glyph_code - SJIS_DIGIT_ZERO + FONT_TILE_DIGIT_ZERO;
            } else {
                switch (code_u16) {
                default: draw_enabled = 0; break;
                case SJIS_PERIOD: tile_index = FONT_TILE_PERIOD; break;
                case SJIS_MINUS: tile_index = FONT_TILE_MINUS; break;
                }
            }
            draw_tile = draw_enabled;
            if (draw_tile != 0) {
                u16 t = tile_index;
                rect.x = (t % 8) * FONT_TILE_WORD_WIDTH + 0x340;
                rect.y = (t / 8) * 16;
                rect.w = FONT_TILE_WORD_WIDTH;
                rect.h = 0x10;
                StoreImage(&rect, tile_buf);
                rect.x = pen_x;
                rect.y = dest_y;
                rect.w = FONT_TILE_WORD_WIDTH;
                rect.h = 0x10;
                LoadImage(&rect, tile_buf);
                DrawSync(GPU_SYNC_WAIT);
            }
            pen_x += FONT_TILE_WORD_WIDTH;
        }
        while ((*cursor) != 0);
    }
}
