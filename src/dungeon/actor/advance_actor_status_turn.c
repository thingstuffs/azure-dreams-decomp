#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon.h"

extern void update_actor_status_and_mp(ActorRecord *);

/* Processes active status, counts completed transitions, and dispatches follow-up work. */
void advance_actor_status_turn(ActorRecord *actor, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *state) {
    s16 previous_status;

    if (state->pending_turn_updates > 0) {
        previous_status = (s8)((u8)state->pending_turn_updates + 0);
        state->target = 0;
        update_actor_status_and_mp(state);
        if (previous_status != 0 && state->pending_turn_updates == 0) {
            state->hp--;
        }
        if (state->hp == 0) {
            g_dungeon_status.pending_display_owner = NODE_HEADER(state);
            begin_actor_display_action(actor, action_context, sprite, 0);
            return;
        }
    }
    if (state->hp_delta != 0) {
        begin_ready_actor_directional_action(actor, action_context, sprite, 0);
    }
}
