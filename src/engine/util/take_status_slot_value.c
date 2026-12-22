#include "common.h"
#include "shared/actor_status.h"
#include "shared/entity.h"
#include "engine/util.h"


/* Clear the last slot of the requested type and return its value, or zero if absent. */
s32 take_status_slot_value(ActorRecord *actor, s8 type) {
    s32 slot_index;

    for (slot_index = 3; slot_index >= 0; slot_index--) {
        if (actor->status[slot_index].type == type) {
            s32 value = actor->status[slot_index].value;
            actor->status[slot_index].type = 0;
            actor->status[slot_index].value = 0;
            return value;
        }
    }
    return 0;
}
