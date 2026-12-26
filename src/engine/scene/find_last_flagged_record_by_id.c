#include "shared/sprite_part_command.h"
#include "common.h"
#include "engine/scene.h"


/* Return the last ID match with flag 0x20 (or NULL) and subtract half the entry count from its index (or zero). */
SpritePartCommand *find_last_flagged_record_by_id(SpritePartCommand *entry, s32 want, u16 *idx_out)
{
    u32 entry_count;
    SpritePartCommand *match_address;
    u8 entry_flags;

    match_address = 0;
    *idx_out = 0;
    entry_count = 0;

    do {
        if (entry->flags & SPRITE_PART_CALLBACK) {
            if (entry->clut == want) {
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
