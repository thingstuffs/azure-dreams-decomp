#include "dungeon/player.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"

/* Returns 1 when the attack of the creature may not be lowered, for a party member by the ability of either familiar. */
s32 is_actor_attack_loss_proof(ActorRecord *entity) {
    s32 slot_index;
    ActorRecord *linked_entity;

    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        for (slot_index = COLLAR_SLOT_BLUE; slot_index >= COLLAR_SLOT_RED; slot_index--) {
            linked_entity = dungeon_player_actor->actor.tail.player.familiars[slot_index];
            if ((linked_entity != NULL) && ((linked_entity->creature.talent_flags & TALENT_ATTACK_DOWN_RESIST) != 0)) {
                return 1;
            }
        }
    } else {
        if ((entity->creature.talent_flags & TALENT_ATTACK_DOWN_RESIST) != 0) {
            return 1;
        }
    }
    return 0;
}
