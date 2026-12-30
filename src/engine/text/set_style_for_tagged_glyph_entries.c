#include "common.h"
#include "engine/text.h"
#include "slus.h"
#include "shared/sprite_part_command.h"

/* Sets the style palette of each glyph entry of a text sprite's part list, up to and including the last
 * (SPRITE_PART_LAST). */
void set_style_for_tagged_glyph_entries(SpritePartTexture *entries, s32 style_index) {
    SpritePartTexture *entry = entries;
    s32 glyph_style = style_index;
    u8 flags;

    if (entry != NULL) {
        do {
            set_glyph_style_index(entry, glyph_style);
            flags = entry->flags;
            if (flags & SPRITE_PART_LAST) {
                break;
            }
            entry++;
        } while (1);
    }
}
