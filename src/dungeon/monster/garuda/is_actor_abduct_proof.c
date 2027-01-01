#include "dungeon/player.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor/state.h"
#include "dungeon/level/floor_flags.h"

/* FLOOR_NO_SPAWNS protects everyone from abduction. Either deployed familiar's talent protects the whole party,
 * while other actors rely on their own talent. */
s32 is_actor_abduct_proof(ActorRecord *actor) {
    if (dungeon_floor_flags & FLOOR_NO_SPAWNS) {
        return 1;
    }
    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        s32 slot_index;
        for (slot_index = COLLAR_SLOT_BLUE; slot_index >= COLLAR_SLOT_RED; slot_index--) {
            ActorRecord *linked_actor = dungeon_player_actor->actor.tail.player.familiars[slot_index];
            if ((linked_actor != NULL) && (linked_actor->creature.talent_flags & TALENT_ABDUCT_PROOF)) {
                return 1;
            }
        }
    } else if (actor->creature.talent_flags & TALENT_ABDUCT_PROOF) {
        return 1;
    }
    return 0;
}
