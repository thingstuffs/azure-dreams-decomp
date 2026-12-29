#include "common.h"
#include "town/person/object.h"
#include "town/person/current_transform_object_data.h"

/* Once the object is no longer current, restore collider mode 1 and install reset_matching_transform_object. */
void restore_collider_mode_when_not_current(TownObjectRecord *object) {
    if (current_transform_object != object) {
        object->collider.head.mode = COLLIDER_SCRIPT;
        object->state_callback = &reset_matching_transform_object;
    }
}
