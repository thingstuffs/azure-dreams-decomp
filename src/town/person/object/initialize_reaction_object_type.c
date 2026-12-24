#include "common.h"
#include "town/person/state_callbacks_api.h"
#include "shared/town_object.h"
#include "town/person/object.h"

#include "town/person/object/initialize_object_entries_api.h"
#include "town/data.h"


/* Initialize the object and set its handler and initial value. */
void init_reaction_object_with_timer(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    initialize_object_entries(object, sprite, timed_reaction_entries);
    object->state_callback = wait_then_choose_direction;
    object->timer = 0x15;
}
