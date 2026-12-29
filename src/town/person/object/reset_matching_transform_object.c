#include "common.h"
#include "town/person/object.h"
#include "town/person/current_transform_object_data.h"

/* Reset the current object's mode and callback when its address matches. */
void reset_matching_transform_object(TownObjectRecord *object) {
    TownObjectRecord *current_object = current_transform_object;
    if (current_object == object) {
        current_object->collider.head.mode = COLLIDER_DEFAULT;
        current_object->state_callback = &restore_collider_mode_when_not_current;
    }
}
