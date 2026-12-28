#include "common.h"
#include "engine/text.h"
#include "slus.h"
#include "shared/sprite_part_command.h"

/* Fills one glyph entry of a text sprite's part list (decode_fullwidth_text builds the list): a textured part
 * command (code 0x2C) on texture page 0x1F with the style's palette (0x7C80 + style, 0x7C88 + style for style flag
 * 0x10) and the glyph's texture rectangle. */
void initialize_styled_glyph_rectangle(s32 data_id, s32 style_flags, SpritePartTexture *glyph)
{
    s32 style_index = style_flags & 0xF;

    glyph->code = GPU_POLY_FT4;
    glyph->tpage = 0x1F;
    glyph->flags = 0;
    glyph->clut = style_index + CLUT_ID(0, 498);
    if (style_flags & 0x10) {
        glyph->clut = style_index + CLUT_ID(128, 498);
    }
    glyph_id_to_rect(data_id & 0xFF, &glyph->u0);
}

/* Sets a glyph entry's signed offsets from its text column and row (decode_fullwidth_text passes the column, the
 * row, the spacing and zero). */
void set_descriptor_grid_byte_coordinates(SpritePartTexture *glyph, int width, int height, int column, int row)
{
    int x_offset = (width * column) / 2 - 0x80;
    glyph->offset_x = width * 4 + x_offset;
    glyph->offset_y = height * (row + 0x10) - 0x80;
}
