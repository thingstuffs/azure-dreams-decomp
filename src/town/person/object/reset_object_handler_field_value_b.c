/* Reset object handler field 72 value 400. */
#include "common.h"
#include "shared/object_index_slots.h"


#include "town/person/object/object_entries_aliases.h"
#include "town/person/object.h"
#include "town/person/object_setup.h"
#include "shared/direction.h"


void reset_person_heading_quarter_turn(TownObjectRecord *object, struct ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, object->descriptor->entries[5]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = apply_object_setup_update;
    object->heading = ANGLE_QUARTER_TURN;
}
