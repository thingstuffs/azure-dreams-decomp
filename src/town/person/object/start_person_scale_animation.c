#include "town/person.h"
#include "shared/object_index_slots.h"
#include "town/person/object.h"

/* Show the descriptor's entry list 7, clear the slot's motion ID, and start the ten-update scale animation. */
void start_person_scale_animation(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[7]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = animate_scale_and_restore;
    object->timer = 10;
}
