#include "common.h"
#include "engine/text.h"
#include "slus/data.h"
#include "shared/sprite_part_command.h"

/* Sets a glyph entry's texture rectangle (u0, v0, width, height) from a code using its table-selected encoding:
 * four computed bytes, or in the word case the four bytes as one packed word. build_positioned_text_glyphs passes the
 * glyph entry it is filling (a textured part command). */
SpritePartTexture *decode_glyph_fields(SpritePartTexture *glyph, s32 code) {
    u8 code_index = code;
    u8 *flags_entry = glyph_code_flags + code_index;
    u8 flags = *flags_entry;
    s32 texture_coord;

    if (flags & (GLYPH_DIGIT | GLYPH_ASCII)) {
        texture_coord = (code & 0xF) << 3;
        glyph->rect.u0 = texture_coord;
        texture_coord = (u32)(code & 0x70) >> 1;
        glyph->rect.v0 = texture_coord;
        glyph->rect.width = 8;
        glyph->rect.height = 8;
    } else if (flags & GLYPH_KATAKANA) {
        texture_coord = (code & 0xF) << 3;
        glyph->rect.u0 = texture_coord;
        texture_coord = (code & 0xF0) - 0x60;
        glyph->rect.v0 = texture_coord;
        glyph->rect.width = 8;
        glyph->rect.height = 8;
    } else if (flags & GLYPH_FROM_TABLE) {
        /* BYTES: the four texture bytes are stored as one word; separate members give four stores. */
        *(s32 *)&glyph->rect = packed_glyph_rectangles[code_index];
    }

    return glyph;
}
