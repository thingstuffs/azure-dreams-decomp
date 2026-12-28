#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object_setup.h"
#include "town/person.h"
#include "town/person/object.h"
#include "shared/direction.h"

/* Turns the person to heading ANGLE_STEP, clears its motion ID and restores its normal setup at once. */
void set_object_heading_and_apply_setup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[1]);
    object_index_slots[object->slot].motion_id = 0;
    object->heading = ANGLE_STEP;
    reset_person_animation_and_script_handler(object, position, sprite);
}
