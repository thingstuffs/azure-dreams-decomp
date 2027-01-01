#include "common.h"
#include "shared/object_index_slots.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"

// Load the descriptor's entry 2 animations, clear the motion ID and start a move of 32 updates back to the saved position.
void start_person_return_to_saved_position(TownObjectRecord *object, ObjectPosition *unused_position,
                                           SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[2]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = interpolate_person_to_saved_position;
    object->timer = 32;
}
