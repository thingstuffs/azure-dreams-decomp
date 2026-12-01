#include "common.h"
#include "engine/texture.h"

/* Searches six sprite_resource_slots for the requested ID and returns its index, or -1 when absent. */
s32 find_sprite_resource_slot_by_id(s32 slot_id) {
    SpriteResourceSlot *slot;
    s32 match_index = -1;
    s32 slot_index = 0;
    slot = sprite_resource_slots;

    for (; slot_index < 6; slot_index++, slot++) {
        if (slot->id == slot_id) {
            match_index = slot_index;
            break;
        }
    }
    return match_index;
}
