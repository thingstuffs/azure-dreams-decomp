#include "common.h"
#include "shared/object_index_slots.h"

#include "shared/town_object.h"
#include "dungeon/actor/object.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"

/* Sets the object's directional animations, clears its script motion ID and starts func_800CB570 with a count of
 * ten. */
void initialize_object_with_ten_tick_counter(struct TownObjectRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {

    set_direction_animations(object, sprite, long_countdown_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = &func_800CB570;
    object->timer = 0xA;
}
