#include "dungeon/player.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"

/* Returns 1 when the creature, or for a party member either familiar, is proof against poison. */
s32 is_actor_poison_proof(ActorRecord *entity) {
    s32 slot_index;
    u32 talent_mask;
    ActorRecord *candidate;

    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        slot_index = COLLAR_SLOT_BLUE;
        talent_mask = TALENT_POISON_PROOF;
        while (slot_index >= COLLAR_SLOT_RED) {
            candidate = dungeon_player_actor->actor.tail.player.familiars[slot_index];
            if (candidate != NULL && (candidate->creature.talent_flags & talent_mask)) {
                return 1;
            }
            slot_index--;
        }
    } else {
        if (entity->creature.talent_flags & TALENT_POISON_PROOF) {
            return 1;
        }
    }
    return 0;
}
