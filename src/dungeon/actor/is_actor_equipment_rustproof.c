#include "dungeon/player.h"
#include "common.h"
#include "dungeon/actor/object.h"
#include "shared/record_ptrs.h"
#include "shared/actor_property_flags.h"

/* Returns 1 when the actor is a party member and either familiar is rustproof. */
s32 is_actor_equipment_rustproof(ActorRecord *actor) {
    s32 slot_index;
    ActorRecord *linked_object;

    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        for (slot_index = COLLAR_SLOT_BLUE; slot_index >= COLLAR_SLOT_RED; slot_index--) {
            linked_object = dungeon_player_actor->actor.tail.player.familiars[slot_index];
            if ((linked_object != NULL) && (linked_object->creature.talent_flags & TALENT_RUSTPROOF)) {
                return 1;
            }
        }
    }
    return 0;
}
