#include "common.h"
#include "shared/town_object.h"
#include "town/person/state.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/person/state_updates.h"
#include "engine/window.h"
#include "town/person/object.h"


/* Initializes the object, assigns its state data, and sets a value in multiples of 21. */
void start_random_wait_before_moving(TownObjectRecord *object, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    set_direction_animations((object), sprite, *object->animation_tables.lists);
    object->state_callback = &wait_then_choose_roaming_action;
    object->timer = ((scale_random_by_limit(4) & 0xFFFF) * 0x15) + 0x15;
}
