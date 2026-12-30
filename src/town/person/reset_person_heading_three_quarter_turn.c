#include "town/person.h"
#include "shared/object_index_slots.h"
#include "town/person/object_setup.h"
#include "shared/direction.h"

/* Start descriptor entry list 5, clear the slot's motion, face three quarters of a turn and hand over to
 * apply_object_setup_update. */
void reset_person_heading_three_quarter_turn(TownObjectRecord *object, ObjectPosition *unused_position,
                                             SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[5]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = apply_object_setup_update;
    object->heading = 3 * ANGLE_QUARTER_TURN;
}
