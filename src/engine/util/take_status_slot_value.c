#include "common.h"
#include "shared/actor_status.h"
#include "shared/entity.h"
#include "engine/util.h"
#include "shared/actor_status_ids.h"


/* Clear the last slot of the requested type and return its value, or zero if absent. */
s32 take_status_slot_value(ActorRecord *actor, s8 type) {
    s32 slot_index;

    for (slot_index = ACTOR_LAST_STATUS_SLOT; slot_index >= 0; slot_index--) {
        if (actor->creature.status[slot_index].type == type) {
            s32 value = actor->creature.status[slot_index].timer;
            actor->creature.status[slot_index].type = STATUS_NONE;
            actor->creature.status[slot_index].timer = 0;
            return value;
        }
    }
    return 0;
}
