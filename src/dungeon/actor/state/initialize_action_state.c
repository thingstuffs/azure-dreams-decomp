#include "common.h"
#include "dungeon/actor/state.h"
#include "shared/entity.h"

/* Start the actor action and reset its phase and callback. */
void initialize_action_state_29(struct ActorRecord *state, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite, struct ActorRecord *unused_actor) {
    state->action_id = 0x29;
    state->action_phase = 0;
    state->unk_8C.handler = 0;
}
