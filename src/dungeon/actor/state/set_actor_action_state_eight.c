#include "common.h"
#include "dungeon/actor/state.h"
#include "m2c_compat.h"


/* Sets the actor's action to 8 with a timer of 0x40, clears its phase and action handler, and updates its flags. */
void set_actor_action_state_eight(ActorRecord *body, void *unused_position, void *unused_context) {
    body->action_id = 8;
    body->action_timer = 0x40;
    body->action_phase = 0;
    body->unk_8C.word = 0;
    body->flags1C = (body->flags1C | 0x04000000) & ~0x1638;
}
