#include "common.h"
#include "town/person/object_setup.h"
#include "shared/object_index_slots.h"
#include "town/person/object.h"
#include "town/person_callbacks_api.h"




/* Install call_object_callback and run_person_script_motion, hold the animation and deactivate the collider and
 * slot. */
void initialize_object_handlers(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    object->state_callback = call_object_callback;
    object->animation_hold = 1;
    object->handler = run_person_script_motion;
    object->collider.head.active = 0;
    object_index_slots[object->slot].active = 0;
}
