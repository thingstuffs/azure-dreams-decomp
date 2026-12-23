#include "town/person_callbacks_api.h"
#include "common.h"
#include "shared/town_object.h"
#include "town/person/state_updates.h"
#include "engine/script.h"
#include "town/person.h"
#include "town/scene/collision.h"
#include "shared/object_index_slots.h"

extern TownIndexedHandler common_script_handlers[];

/* Dispatches the record handler or clears its pending state. */
void dispatch_record_handler(TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite, int check_arg) {
    s8 motion_id;

    if (service_script_controller() == 0) {
        dispatch_object_state(object, position, sprite);
        if (&object->collider.head == town_actor_control.collider.head.selected) {
            town_actor_control.collider.head.selected = 0;
        }
        return;
    }
    motion_id = object_index_slots[object->slot].motion_id;
    if (motion_id >= 2 && motion_id < 22) {
        common_script_handlers[motion_id](object, position, sprite);
    } else if (motion_id >= 22) {
        object->indexed_handlers[motion_id - 22](object, position, sprite);
    } else if (motion_id < 0) {
        object_index_slots[object->slot].motion_id = 0;
        dispatch_object_state(object, position, sprite);
    }
}
