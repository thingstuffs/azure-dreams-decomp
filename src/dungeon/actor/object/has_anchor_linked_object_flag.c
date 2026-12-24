#include "dungeon/player.h"
#include "common.h"
#include "dungeon/actor/object.h"
#include "shared/record_ptrs.h"
#include "shared/actor_property_flags.h"



/* Returns 1 when the actor is a party member and either familiar is rustproof. */
s32 has_anchor_linked_object_flag(ActorRecord *actor) {
    s32 slot_index;
    ActorRecord *linked_object;

    if (actor->flags14 & ACTOR_PARTY_MEMBER) {
        for (slot_index = 1; slot_index >= 0; slot_index--) {
            linked_object = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
            if ((linked_object != NULL) && (linked_object->status_flags & TALENT_RUSTPROOF)) {
                return 1;
            }
        }
    }
    return 0;
}
