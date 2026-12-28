#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/initialize_object_entries_api.h"

#include "town/person/object_setup.h"
#include "town/person/motion.h"
#include "town/person/position.h"
#include "town/person/object.h"

/* Load animation set 5, clear the motion ID and face the target point; the next call restores the normal setup. */
void initialize_object_animation_and_facing(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[5]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = apply_object_setup_update;
    object->heading = get_heading_to_point(
        object->target_x,
        object->target_y,
        position);
}
