#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor.h"


/* Checks the entity or its two linked objects for the 0x20000000 state flag. */
s32 check_entity_flag_20000000(ActorRecord *entity) {
    s32 slot_index;
    u32 state_mask;
    unsigned long slots_base;
    unsigned long slot;
    ActorRecord *candidate;

    if (entity->flags14 & 0x4000) {
        slot_index = 1;
        slots_base = (unsigned long)*(u8 **)(&dungeon_actor_ring_anchor);
        state_mask = 0x20000000;
        slot = slots_base + 4;
        while (slot_index >= 0) {
            candidate = *(ActorRecord **)(slot + 0xAC);
            if (candidate != 0 && (candidate->status_flags & state_mask)) {
                return 1;
            }
            slot_index--;
            slot -= 4;
        }
    } else {
        if (entity->status_flags & 0x20000000) {
            return 1;
        }
    }
    return 0;
}
