#include "common.h"

#include "town/person/object/set_direction_animations.h"
#include "shared/town_object.h"
#include "engine/window.h"
#include "shared/entity.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/data.h"

// Select the waiting animations and set a random countdown of 21, 42, 63 or 84 before choosing the next action.
void start_random_wait_select_setup(TownObjectRecord *object, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, person_random_wait_entries);
    object->state_callback = &count_down_and_select_next_setup;
    object->timer = ((scale_random_by_limit(4) & 0xFFFF) * 0x15) + 0x15;
}
