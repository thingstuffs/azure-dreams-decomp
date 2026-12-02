#include "common.h"
#include "town/event/object_setup.h"
#include "m2c_compat.h"
#include "town/event.h"
extern M2C_UNK town_default_actor_sprite_commands;


/* Initialize the actor's action using town_default_actor_sprite_commands. */
void initialize_actor_action_with_default_data(TownObjectRecord *actor, ObjectPosition *action_id, struct SpriteFrameState *action_state) {
    initialize_actor_action_with_defaults(actor, action_id, action_state, &town_default_actor_sprite_commands);
}
