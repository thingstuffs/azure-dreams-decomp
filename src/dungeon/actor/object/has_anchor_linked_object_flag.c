#include "dungeon/player.h"
#include "common.h"
#include "dungeon/actor/object.h"
#include "shared/record_ptrs.h"

#ifndef NULL
#define NULL 0
#endif


/* Return whether an enabled object has either linked object flagged with bit 0x10000. */
s32 has_anchor_linked_object_flag(void *object_data) {
    ActorRecord *object = object_data;

    s32 slot_index;
    ActorRecord *linked_object;
    void *slot_base;

    if (object->flags14 & 0x4000) {
        slot_index = 1;
        slot_base = (u8 *)dungeon_actor_ring_anchor + 4;
        do {
            linked_object = ((FamiliarItemSlotView *)slot_base)->familiar;
            if ((linked_object != NULL) && (linked_object->status_flags & 0x10000)) {
                return 1;
            }
            slot_index -= 1;
            slot_base -= 4;
        } while (slot_index >= 0);
    }
    return 0;
}
