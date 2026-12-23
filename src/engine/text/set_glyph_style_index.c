#include "common.h"
#include "engine/text.h"
#include "slus.h"
#include "shared/sprite_part_command.h"

/* Sets the style palette of each glyph entry of a text sprite's part list, through the entry with flag 0x80 (the
 * last). */
void set_style_for_tagged_glyph_entries(SpritePartTexture *entries, s32 process_arg)
{
    SpritePartTexture *entry = entries;
    s32 entry_process_arg = process_arg;

    if (entry != 0) {
        do {
            set_glyph_style_index(entry, entry_process_arg);
            /* BYTES: The end mark is read as an unsigned byte here; a signed test changes the load. */
            if ((u8)entry->flags & 0x80) {
                break;
            }
            entry++;
        } while (1);
    }
}
