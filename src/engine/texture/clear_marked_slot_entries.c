#include "common.h"
#include "engine/texture.h"
#include "sdk/libc.h"

/* Clears each of the six entries whose flags have bit 0 set. */
void clear_marked_slot_entries(void) {
    s32 slot_index;
    SpriteResourceSlot *slot;

    slot_index = 0;
    slot = sprite_resource_slots;
    while (slot_index < 6) {
        if (slot->flags & SPRITE_RESOURCE_PURGE) {
            bzero(slot, 8);
        }
        slot_index++;
        slot++;
    }
}
