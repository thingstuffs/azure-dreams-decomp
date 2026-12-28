#include "common.h"
#include "engine/text.h"
#include "slus.h"
#include "shared/sprite_part_command.h"

/* Sets the style palette of each glyph entry of a text sprite's part list, up to and including the last
 * (SPRITE_PART_LAST). */
void set_style_for_tagged_glyph_entries(SpritePartTexture *entries, s32 process_arg)
{
    SpritePartTexture *entry = entries;
    s32 entry_process_arg = process_arg;
    u8 flags;

    if (entry != 0) {
        do {
            set_glyph_style_index(entry, entry_process_arg);
            flags = entry->flags;
            if (flags & SPRITE_PART_LAST) {
                break;
            }
            entry++;
        } while (1);
    }
}
