#include "dungeon/player.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor/state.h"
#include "dungeon/level/floor_flags.h"

/* Returns 1 when a Garuda may not carry the actor off: on a scripted or boss floor, or by the ability of the creature,
 * for a party member of either familiar. */
s32 check_global_or_linked_flag_20000(ActorRecord *actor) {
    if (dungeon_floor_flags & FLOOR_NO_SPAWNS) {
        return 1;
    }
    if (actor->flags14 & ACTOR_PARTY_MEMBER) {
        s32 slot_index;
        for (slot_index = 1; slot_index >= 0; slot_index--) {
            ActorRecord *linked_actor = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
            if ((linked_actor != 0) && (linked_actor->status_flags & TALENT_ABDUCT_PROOF)) {
                return 1;
            }
        }
    } else if (actor->status_flags & TALENT_ABDUCT_PROOF) {
        return 1;
    }
    return 0;
}
