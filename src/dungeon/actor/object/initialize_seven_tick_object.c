#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "dungeon/actor/object.h"
#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"

/* Starts a town object's 7-tick step: sets the animation for its heading, clears its slot's motion id and installs
 * the next handler. */
void init_object_with_seven_tick_counter(TownObjectRecord *object, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, short_countdown_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = update_counter_and_start_entity_countdown;
    object->timer = 7;
}
