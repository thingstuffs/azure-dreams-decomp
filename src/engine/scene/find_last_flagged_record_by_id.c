#include "shared/sprite_part_command.h"
#include "common.h"
#include "engine/scene.h"


/* Return the last callback part whose clut is the wanted value, or NULL; store its index, or 0, less half the number
 * of parts. */
SpritePartCommand *find_last_flagged_record_by_id(SpritePartCommand *entry, s32 target_id, u16 *idx_out)
{
    u32 entry_count;
    SpritePartCommand *match_address;
    u8 entry_flags;

    match_address = 0;
    *idx_out = 0;
    entry_count = 0;

    do {
        if (entry->flags & SPRITE_PART_CALLBACK) {
            if (entry->clut == target_id) {
                match_address = entry;
                *idx_out = entry_count;
            }
        }
        entry_count++;
        entry_flags = entry->flags;
        entry++;
    } while (!(entry_flags & SPRITE_PART_LAST));

    *idx_out = *idx_out - (entry_count >> 1);
    return match_address;
}
