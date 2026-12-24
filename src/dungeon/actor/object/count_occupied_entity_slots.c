#include "dungeon/player.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor/object.h"
#include "shared/actor_property_flags.h"




/* Counts the two occupied slots when the current entity has flag 8 set. */
s32 count_occupied_entity_slots(ActorRecord *entity) {
    s32 slot_index;
    s32 active_count;

    active_count = 0;
    if (entity == dungeon_actor_ring_anchor) {
        slot_index = 1;
        do {
            /*
             * BUG: this counts familiar slots but tests Koh's talent flags. Test each familiar instead; their
             * Strength increased bonus is otherwise lost.
             * Found and documented by the Azure Dreams community
             * (adrando.com/guide/bugs.html).
             */
            if ((entity->tail.player.familiars[slot_index] != 0) && (dungeon_actor_ring_anchor->status_flags & TALENT_STRENGTH_INCREASED)) {
                active_count += 1;
            }
            slot_index -= 1;
        } while (slot_index >= 0);
    }
    return active_count;
}
