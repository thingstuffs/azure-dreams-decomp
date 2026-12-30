#include "common.h"
#include "shared/town_object.h"
#include "dungeon/actor/object.h"
#include "town/person/object/set_direction_animations.h"

#include "shared/object_index_slots.h"
#include "town/person/object.h"

/* Starts a town object's 6-tick countdown: sets the animation for its heading, clears its slot's motion id and
 * installs the countdown. */
void init_object_with_six_tick_counter(struct TownObjectRecord *object, ObjectPosition *unused_position,
                                       struct SpriteFrameState *sprite) {

    set_direction_animations(object, sprite, short_countdown_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = &install_object_handler_after_countdown;
    object->timer = 6;
}
