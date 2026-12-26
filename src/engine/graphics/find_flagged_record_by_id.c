#include "common.h"
#include "engine/graphics.h"

/* Returns the first active record with the requested ID, or NULL at the end of the array. */
SpritePartCommand *find_flagged_record_by_id(SpritePartCommand *entry, u32 target_id) {
    for (;;) {
        if ((entry->flags & SPRITE_PART_CALLBACK) && entry->clut == target_id) {
            return entry;
        }
        if (entry->flags & SPRITE_PART_LAST) {
            break;
        }
        entry++;
    }
    return 0;
}
