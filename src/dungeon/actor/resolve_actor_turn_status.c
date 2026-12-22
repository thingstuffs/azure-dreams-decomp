#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"

/* Updates the actor state, consumes completed counts, and dispatches its action. */
void resolve_actor_turn_status(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *state) {
    s16 old_count;

    if (!(g_dungeon_status.flags & 0x2000)) {
        if (state->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, state);
            return;
        }
        if (actor->action_id != 0xE) {
            actor->action_id = 0xE;
        }
    }
    if (state->pending_turn_updates > 0) {
        old_count = (s8)((u8)state->pending_turn_updates + 0);
        state->target = 0;
        update_actor_status_and_mp(state);
        if ((old_count != 0) && (state->pending_turn_updates == 0)) {
            state->hp -= 1;
        }
        if (state->hp == 0) {
            g_dungeon_status.pending_display_owner = NODE_HEADER(state);
            begin_actor_display_action(actor, position, sprite, 0);
            return;
        }
    }
    if (state->hp_delta != 0) {
        begin_ready_actor_directional_action(actor, position, sprite, 0);
    }
}
