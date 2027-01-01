#include "engine/message/data.h"
#include "engine/message.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_index_slots.h"
#include "town/person.h"

/* anyone_now_pos_get: store the actor's current position in the script variables. */
void anyone_now_pos_get(s32 person_id) {
    ScriptController *controller = &runtime_script_state;
    ObjectNodeHeader *actor;
    ObjectPosition *position;

    if (person_id != 0) {
        actor = object_index_slots[person_id].node;
        if (actor != NULL) {
            position = actor->position;
            controller->script_data.variables[TOWN_VAR_X] = position->x.w.i;
            controller->script_data.variables[TOWN_VAR_Y] = position->y.w.i;
            controller->script_data.variables[3] = position->z.w.i;
        }
    }
}
