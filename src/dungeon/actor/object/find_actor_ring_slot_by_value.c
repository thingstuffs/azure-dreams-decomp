#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "dungeon/actor/object.h"


/* Finds the first matching value in the four slots at offset 0xE4, or returns -1. */
s32 find_actor_ring_slot_by_value(ActorRecord *target_actor) {
    s32 slot;
    ActorRecord **slot_ptr;
    ActorRecord *slot_value;
    s16 match_index;

    slot = 0;
    slot_ptr = (ActorRecord **)dungeon_actor_ring_anchor;
    do {
        slot_value = slot_ptr[0x39];
        if (slot_value != target_actor) {
            slot++;
            slot_ptr++;
            continue;
        }
        match_index = (s16)slot;
        return match_index;
    } while (slot < 4);
    return -1;
}
