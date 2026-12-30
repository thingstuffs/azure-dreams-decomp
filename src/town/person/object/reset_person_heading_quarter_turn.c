/* Load descriptor entry 5, clear the motion ID and face a quarter turn. Restore normal setup on the next handler
 * call. */
#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/object_entries_aliases.h"
#include "town/person/object.h"
#include "town/person/object_setup.h"
#include "shared/direction.h"

void reset_person_heading_quarter_turn(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                       SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[5]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = apply_object_setup_update;
    object->heading = ANGLE_QUARTER_TURN;
}
