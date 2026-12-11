#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/camera.h"
#include "engine/text.h"
#include "slus.h"
#include "shared/sprite_part_command.h"

/* Decodes fullwidth text into a glyph list (one textured part command per visible glyph, its palette by style and its
 * offsets by column and row) and marks the last entry with flag 0x80; returns the list, or null when it is empty. */
void *decode_fullwidth_text(void *entries, u8 *text, s32 initial_style)
{
    SpritePartTexture *entry = (SpritePartTexture *)entries;
    u8 *cursor = text;
    s32 style = initial_style;
    s32 length = 0;
    s32 row = length;
    s32 spacing = length;
    SpritePartTexture *first_entry = (SpritePartTexture *)entries;
    u8 ch;

    if (cursor == 0) {
        return 0;
    }

    ch = *cursor;
    if (ch != 0) {
        do {
            if (ch == ' ') {
                cursor++;
                length++;
            } else if (ch == 8) {
                cursor++;
                style = *cursor++ - 0x30;
            } else if (ch == 0xA) {
                cursor++;
                length = 0;
                row++;
            } else if (ch == 9) {
                cursor++;
                ch = *cursor;
                if (ch == 's') {
                    cursor++;
                    spacing = *cursor - 0x30;
                } else {
                    s32 length_bias = length - 0x30;
                    length = length_bias + ch;
                }
                cursor++;
            } else {
                u8 glyph_hi = cursor[0];
                u8 glyph_lo = cursor[1];
                u8 glyph = (u8)map_fullwidth_character_to_glyph_byte(glyph_lo | (glyph_hi << 8));
                /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence). */
                do {
                    cursor += 2;
                } while (0);
                if (glyph != ' ') {
                    initialize_styled_glyph_rectangle(glyph, style, entry);
                    set_glyph_style_index(entry, style);
                    set_descriptor_grid_byte_coordinates(entry, length, row, spacing, 0);
                    entry++;
                }
                length += 2;
            }
            ch = *cursor;
        } while (ch != 0);
    }

    if (entry != first_entry) {
        entry[-1].flags = entry[-1].flags | 0x80;
    } else {
        first_entry = 0;
    }
    return first_entry;
}
