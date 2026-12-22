#include "common.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "dungeon/actor/object.h"
#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/object.h"

void D_800CB21C(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* Initialize the object's state, clear its slot flag, and set its counter to seven. */
void initialize_object_with_seven_tick_counter(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, short_countdown_heading_entries);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = &D_800CB21C;
    object->timer = 7;
}
