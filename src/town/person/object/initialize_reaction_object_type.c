#include "common.h"
#include "town/person/state_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/object.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/data.h"


/* Select the timed reaction animations and set a 21-tick wait before choosing a roaming direction. */
void init_reaction_object_with_timer(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, timed_reaction_entries);
    object->state_callback = wait_then_choose_roaming_action;
    object->timer = 0x15;
}
