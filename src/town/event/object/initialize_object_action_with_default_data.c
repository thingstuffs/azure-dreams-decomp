#include "common.h"
#include "town/event/default_object_data.h"
#include "town/event/object_setup.h"
#include "town/event/object.h"
#include "town/event.h"

/* Initialize the object's action state using town_default_object_sprite_commands. */
void initialize_object_action_with_default_data(TownObjectRecord *object, ObjectPosition *action, struct SpriteFrameState *state) {
    initialize_actor_action_with_defaults(object, action, state, town_default_object_sprite_commands);
}
