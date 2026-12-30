#include "common.h"
#include "town/event/default_object_data.h"
#include "town/event/object_setup.h"
#include "town/event/object.h"
#include "town/event.h"

/* Initialize the object's action state using town_default_object_sprite_commands. */
void init_object_action_with_default_data(TownObjectRecord *object, ObjectPosition *position,
                                          struct SpriteFrameState *sprite) {
    init_actor_action_with_defaults(object, position, sprite, town_default_object_sprite_commands);
}
