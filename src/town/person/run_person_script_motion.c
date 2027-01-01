#include "town/person_callbacks_api.h"
#include "common.h"
#include "shared/town_object.h"
#include "town/person/state_updates.h"
#include "engine/script.h"
#include "town/person.h"
#include "town/scene/collision.h"
#include "shared/object_index_slots.h"
#include "script_symbols.h"

/* With no script or map change pending, run the normal state and clear this person's selection. Otherwise dispatch
 * IDs 2 and up, or cancel a negative ID and run the normal state. */
void run_person_script_motion(TownObjectRecord *object, struct ObjectPosition *position,
                              struct SpriteFrameState *sprite, int unused_arg) {
    s8 motion_id;

    if (is_runtime_script_or_map_change_pending() == 0) {
        dispatch_object_state(object, position, sprite);
        if (&object->collider.head == town_actor_control.collider.head.selected) {
            town_actor_control.collider.head.selected = NULL;
        }
        return;
    }
    motion_id = object_index_slots[object->slot].motion_id;
    if (motion_id >= 2 && motion_id < DFLT_END_PSN_DM) {
        common_script_handlers[motion_id](object, position, sprite);
    } else if (motion_id >= DFLT_END_PSN_DM) {
        object->indexed_handlers[motion_id - DFLT_END_PSN_DM](object, position, sprite);
    } else if (motion_id < 0) {
        object_index_slots[object->slot].motion_id = 0;
        dispatch_object_state(object, position, sprite);
    }
}
