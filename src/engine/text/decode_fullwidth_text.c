#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/camera.h"
#include "engine/text.h"
#include "slus.h"
#include "shared/sprite_part_command.h"
#include "slus/display_commands.h"

/* Decodes fullwidth text into a glyph list (one textured part per visible glyph, placed by column and row), ending in
 * SPRITE_PART_LAST; returns it, or null if empty. */
CommandSlot *decode_fullwidth_text(SpritePartTexture *entries, const char *text, s32 initial_style) {
    SpritePartTexture *entry = entries;
    u8 *cursor = text;
    s32 style = initial_style;
    s32 column = 0;
    s32 row = column;
    s32 spacing = column;
    SpritePartTexture *first_entry = entries;
    u8 ch;

    if (cursor == NULL) {
        return NULL;
    }

    ch = *cursor;
    if (ch != 0) {
        do {
            if (ch == ' ') {
                cursor++;
                column++;
            } else if (ch == 8) {
                cursor++;
                style = *cursor++ - 0x30;
            } else if (ch == 0xA) {
                cursor++;
                column = 0;
                row++;
            } else if (ch == 9) {
                cursor++;
                ch = *cursor;
                if (ch == 's') {
                    cursor++;
                    spacing = *cursor - 0x30;
                } else {
                    column += ch - '0';
                }
                cursor++;
            } else {
                u8 glyph_hi = cursor[0];
                u8 glyph_lo = cursor[1];
                u8 glyph = map_fullwidth_character_to_glyph_byte(glyph_lo | (glyph_hi << 8));
                /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
                do {
                    cursor += TEXT_CELL_BYTES;
                } while (0);
                if (glyph != ' ') {
                    init_styled_glyph_rectangle(glyph, style, entry);
                    set_glyph_style_index(entry, style);
                    set_descriptor_grid_byte_coordinates(entry, column, row, spacing, 0);
                    entry++;
                }
                column += 2;
            }
            ch = *cursor;
        } while (ch != 0);
    }

    if (entry != first_entry) {
        entry[-1].flags |= SPRITE_PART_LAST;
    } else {
        first_entry = NULL;
    }
    /* The glyphs are textured parts, one kind of the commands that a list may hold. */
    return (CommandSlot *)first_entry;
}
