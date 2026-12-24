#include "common.h"
#include "sdk/libgpu.h"
#include "shared/catalog_text.h"
#include "town/menu.h"


/* Draws two-byte encoded text, advancing horizontally for each available glyph. */
void draw_cached_catalog_text(u8 *text, s16 start_x, s16 y) {
    s16 x;
    s16 *glyph;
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
            glyph = get_cached_catalog_glyph((code_hi << 8) | code_lo);
            if (glyph != NULL) {
                LoadTPage((u32 *)glyph, 0, 0, x, y, 0xC, 0x10);
                x += 3;
            }
        } while (*cursor != 0);
    }
}
