#include "town/person.h"
#include "shared/object_index_slots.h"
#include "town/person/object_setup.h"
#include "shared/direction.h"

/* Select descriptor list +0x14, clear the slot, and set heading 0xC00. */
void reset_person_heading_three_quarter_turn(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, object->descriptor->entries[5]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = apply_object_setup_update;
    object->heading = 3 * ANGLE_QUARTER_TURN;
}
