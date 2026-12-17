#include "common.h"
#include "dungeon/menu.h"
#include "sdk/libgpu.h"

s32 get_cached_catalog_glyph(); /* Unprototyped: retail call extends the result to this declared width; no shared prototype keeps it */

/* Draws a zero-terminated sequence of two-byte character codes at successive horizontal positions. */
void draw_cached_catalog_text(u8 *text, s16 start_x, s16 y) {
    s16 x;
    s32 glyph;
    u8 *cursor;
    u8 code_hi;
    u8 code_lo;

    cursor = text;
    x = start_x;
    if (*cursor != 0) {
        do {
            code_hi = cursor[0];
            code_lo = cursor[1];
            cursor += 2;
            glyph = get_cached_catalog_glyph(code_lo | (code_hi << 8));
            if (glyph != 0) {
                LoadTPage(glyph, 0, 0, x, (s32) y, 0xC, 0x10);
                x += 3;
            }
        } while (*cursor != 0);
    }
}
