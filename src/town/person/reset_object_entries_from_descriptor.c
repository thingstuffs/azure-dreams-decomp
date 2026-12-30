#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object_setup.h"
#include "town/person.h"

/* Load animation set 5, clear the motion ID and set the heading to 0; the next call restores the normal setup. */
void reset_object_entries_from_descriptor(TownObjectRecord *object, ObjectPosition *unused_position,
                                          SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[5]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = apply_object_setup_update;
    object->heading = 0;
}
