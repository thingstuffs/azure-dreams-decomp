#include "common.h"
#include "dungeon/actor/state.h"
#include "shared/entity.h"
#include "dungeon/player/action_handlers_data.h"

/* Start the actor action and reset its phase and callback. */
void initialize_action_state_29(struct ActorRecord *body, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor) {
    body->action_id = PLAYER_STATE_ITEM_TARGET;
    body->action_phase = 0;
    body->action_callback.handler = 0;
}
