#include "common.h"
#include "town/person/object.h"
#include "town/person/current_transform_object_data.h"

/* Set the object's mode and callback unless it is the excluded object. */
void restore_collider_mode_when_not_current(TownObjectRecord *object) {
    if (current_transform_object != object) {
        object->collider.head.mode = 1;
        object->state_callback = &reset_matching_transform_object;
    }
}
