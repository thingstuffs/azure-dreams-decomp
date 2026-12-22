#include "dungeon/player.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"


/* Checks the entity or its two linked objects for the 0x20000000 state flag. */
s32 check_entity_flag_20000000(ActorRecord *entity) {
    s32 slot_index;
    u32 state_mask;
    ActorRecord *candidate;

    if (entity->flags14 & ACTOR_PARTY_MEMBER) {
        slot_index = 1;
        state_mask = 0x20000000;
        while (slot_index >= 0) {
            candidate = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
            if (candidate != 0 && (candidate->status_flags & state_mask)) {
                return 1;
            }
            slot_index--;
        }
    } else {
        if (entity->status_flags & 0x20000000) {
            return 1;
        }
    }
    return 0;
}
