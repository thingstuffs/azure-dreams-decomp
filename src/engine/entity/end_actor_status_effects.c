#include "common.h"
#include "shared/actor_status.h"
#include "engine/entity.h"

#include "engine/message.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"


/* Clear every status with the given ID on the actor and run the status-ending handling for each one cleared. */
void end_actor_status_effects(ActorRecord *owner, s8 match_type)
{
    s32 slot_index;

    for (slot_index = ACTOR_LAST_STATUS_SLOT; slot_index >= 0; slot_index--) {
        if (owner->creature.status[slot_index].type == match_type) {
            owner->creature.status[slot_index].type = STATUS_NONE;
            owner->creature.status[slot_index].timer = 0;
            end_actor_status_effect(owner, match_type);
        }
    }
}
