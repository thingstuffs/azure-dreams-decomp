#include "common.h"
#include "engine/texture.h"

/*
 * Returns the first of six sprite_resource_slots whose resource is null, or -1 when all are
 * occupied.
 */
s32 find_free_sprite_resource_slot(void)
{
    s32 free_index = -1;
    s32 slot_index = 0;
    SpriteResourceSlot *slot = sprite_resource_slots;

    for (; slot_index < 6; slot_index++, slot++) {
        if (slot->resource == 0) {
            free_index = slot_index;
            break;
        }
    }
    return free_index;
}
