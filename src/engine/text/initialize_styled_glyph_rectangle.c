#include "common.h"
#include "engine/text.h"
#include "slus.h"
#include "shared/sprite_part_command.h"

/* Fills one glyph entry of a text sprite's part list (decode_fullwidth_text builds the list): a textured part
 * command (code 0x2C) on texture page 0x1F with the style's palette (0x7C80 + style, 0x7C88 + style for style flag
 * 0x10) and the glyph's texture rectangle. */
void init_styled_glyph_rectangle(s32 glyph_id, s32 style_flags, SpritePartTexture *glyph) {
    s32 style_index = style_flags & GLYPH_STYLE_INDEX_MASK;

    glyph->code = GPU_POLY_FT4;
    glyph->tpage = GLYPH_PAGE_FULLWIDTH;
    glyph->flags = 0;
    glyph->clut = style_index + CLUT_ID(0, GLYPH_CLUT_ROW);
    if (style_flags & GLYPH_STYLE_ALTERNATE) {
        glyph->clut = style_index + CLUT_ID(GLYPH_ALTERNATE_CLUT_X, GLYPH_CLUT_ROW);
    }
    glyph_id_to_rect(glyph_id & 0xFF, &glyph->rect);
}

/* Sets a glyph entry's signed offsets from its text column and row (decode_fullwidth_text passes the column, the
 * row, the spacing and zero). */
void set_descriptor_grid_byte_coordinates(SpritePartTexture *glyph, int text_column, int text_row, int column_spacing,
                                          int extra_line_spacing) {
    int x_offset = (text_column * column_spacing) / 2 - 128;
    glyph->offset_x = text_column * 4 + x_offset;
    glyph->offset_y = text_row * (extra_line_spacing + 16) - 128;
}
