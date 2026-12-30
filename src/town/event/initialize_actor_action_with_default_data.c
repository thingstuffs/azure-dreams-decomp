#include "common.h"
#include "town/event/default_object_data.h"
#include "town/event/object_setup.h"
#include "town/event.h"

/* Initialize the actor's action using town_default_actor_sprite_commands. */
void init_actor_action_with_default_data(TownObjectRecord *actor, ObjectPosition *position,
                                         struct SpriteFrameState *sprite) {
    init_actor_action_with_defaults(actor, position, sprite, town_default_actor_sprite_commands);
}
