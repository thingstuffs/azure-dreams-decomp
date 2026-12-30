#include "common.h"
#include "shared/object_index_slots.h"

#include "shared/town_object.h"
#include "dungeon/actor/object.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/object.h"

/* Sets the object's directional animations, clears its script motion ID and starts reset_linked_object_animations_after_countdown with a count of
 * ten. */
void init_object_with_ten_tick_counter(struct TownObjectRecord *object, struct ObjectPosition *unused_position,
                                       struct SpriteFrameState *sprite) {

    set_direction_animations(object, sprite, long_countdown_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = &reset_linked_object_animations_after_countdown;
    object->timer = 10;
}
