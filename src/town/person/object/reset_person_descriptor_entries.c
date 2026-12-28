#include "town/person.h"
#include "shared/object_index_slots.h"
#include "town/person/object.h"
#include "town/system.h"

/* Selects the person's animation list 3, clears its motion ID and waits 21 updates before run_setup_on_timer_expiry
 * runs the setup. */
void start_timed_person_animation(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, object->descriptor->entries[3]);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = run_setup_on_timer_expiry;
    object->timer = 0x15;
}
