#include "dungeon/player.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"


/* Returns 1 when the creature, or for a party member either familiar, is proof against poison. */
s32 check_entity_flag_20000000(ActorRecord *entity) {
    s32 slot_index;
    u32 state_mask;
    ActorRecord *candidate;

    if (entity->flags14 & ACTOR_PARTY_MEMBER) {
        slot_index = 1;
        state_mask = TALENT_POISON_PROOF;
        while (slot_index >= 0) {
            candidate = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
            if (candidate != 0 && (candidate->status_flags & state_mask)) {
                return 1;
            }
            slot_index--;
        }
    } else {
        if (entity->status_flags & TALENT_POISON_PROOF) {
            return 1;
        }
    }
    return 0;
}
