#include "common.h"
#include "engine/text.h"
#include "slus.h"
#include "shared/sprite_part_command.h"

/* Builds positioned glyph records from text and embedded formatting commands: \n next line, \tN skips N characters, \tsN sets
 * the space between characters, \bN the style, \fN skips N pixels. */
void *build_positioned_text_glyphs(SpritePartTexture *glyphs, char *text, s32 style)
{
    SpritePartTexture *first_glyph;
    s32 x;
    s32 y;
    s32 spacing;
    s32 x_offset;
    s32 text_byte;
    s32 char_code;
    x = 0;
    y = 0;
    first_glyph = glyphs;
    spacing = 0;
    text_byte = *text;
    if (text_byte != 0) {
        do {
            char_code = text_byte & 0xFF;
            if (char_code == ' ') {
                s32 space_x;

                text += 1;
                space_x = x + 8;
                x = space_x + spacing;
            }
            else if (char_code == '\n') {
                text += 1;
                x = 0;
                y += 8;
            }
            else if (char_code == '\t') {
                text += 1;
                if (*text == 's') {
                    text += 1;
                    spacing = *text - '0';
                }
                else {
                    x += (*text - '0') * (spacing + 8);
                }
                text += 1;
            }
            else if (char_code == '\b') {
                text = read_decimal_digit_value(text + 1, &style);
            }
            else if (char_code == '\f') {
                char *next_text;
                next_text = read_decimal_digit_value(text + 1, &x_offset);
                x += x_offset;
                text = next_text;
            }
            else {
                SpritePartTexture *glyph = glyphs;
                s8 draw_code;
                s32 glyph_width;
                glyph->flags = 0;
                draw_code = GPU_POLY_FT4;
                if (style & 0x80) {
                    draw_code = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
                }
                glyph->offset_x = x - 0x80;
                glyph->code = draw_code;
                glyph->offset_y = y - 0x80;
                glyph->tpage = ((style & 0x300) >> 3) | 0xF;
                set_glyph_style_index(glyph, style);
                decode_glyph_fields(glyph, *text);
                text += 1;
                glyph_width = glyph->width;
                glyphs++;
                x += glyph_width + spacing;
            }
            text_byte = *text;
        }
        while (text_byte != 0);
    }
    if (glyphs != first_glyph) {
        glyphs[-1].flags |= SPRITE_PART_LAST;
    }
    else {
        first_glyph = 0;
    }
    return first_glyph;
}
