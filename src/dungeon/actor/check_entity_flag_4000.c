#include "dungeon/player.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"




/* Checks flag 0x4000 on the entity or its two global linked entities. */
s32 check_entity_flag_4000(ActorRecord *entity) {
    s32 slot_index;
    ActorRecord *linked_entity;

    if (entity->flags14 & ACTOR_PARTY_MEMBER) {
        slot_index = 1;
        do {
            linked_entity = dungeon_actor_ring_anchor->tail.player.familiars[slot_index];
            if ((linked_entity != 0) && ((linked_entity->status_flags & 0x4000) != 0)) {
                return 1;
            }
            slot_index -= 1;
        } while (slot_index >= 0);
    } else {
        if ((entity->status_flags & 0x4000) != 0) {
            return 1;
        }
    }
    return 0;
}
