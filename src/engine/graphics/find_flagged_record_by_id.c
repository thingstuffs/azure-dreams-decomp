#include "common.h"
#include "engine/graphics.h"

/* Returns the first callback sprite part with the given attachment point number, or NULL if there is none. */
SpritePartCommand *find_first_sprite_attachment_by_id(SpritePartCommand *entry, u32 target_id) {
    for (;;) {
        if ((entry->flags & SPRITE_PART_CALLBACK) && entry->clut == target_id) {
            return entry;
        }
        if (entry->flags & SPRITE_PART_LAST) {
            break;
        }
        entry++;
    }
    return NULL;
}
