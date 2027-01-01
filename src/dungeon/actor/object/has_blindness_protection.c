#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor/object.h"

/* Returns 1 if the actor has Blind Proof. For a party member it checks the player's two familiars instead of the
 * actor. */
s32 has_blindness_protection(ActorRecord *entity) {
    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        s32 index;
        for (index = COLLAR_SLOT_BLUE; index >= COLLAR_SLOT_RED; index--) {
            ActorRecord *linked = dungeon_player_actor->actor.tail.player.familiars[index];
            if (linked != NULL && (linked->creature.talent_flags & TALENT_BLIND_PROOF)) {
                return 1;
            }
        }
    } else if (entity->creature.talent_flags & TALENT_BLIND_PROOF) {
        return 1;
    }
    return 0;
}
