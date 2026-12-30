#include "common.h"
#include "shared/town_object.h"
#include "town/person/state.h"

#include "town/person/object/set_direction_animations.h"
#include "town/person/state_updates.h"
#include "engine/window.h"
#include "town/person/object.h"

/* Lets the person rest in the first animation for a random 21, 42, 63 or 84 ticks before choosing a direction. */
void start_random_wait_before_moving(TownObjectRecord *object, ObjectPosition *unused_position,
                                     SpriteFrameState *sprite) {
    set_direction_animations((object), sprite, *object->animation_tables.lists);
    object->state_callback = &wait_then_choose_roaming_action;
    object->timer = ((scale_random_by_limit(4) & 0xFFFF) * 0x15) + 0x15;
}
