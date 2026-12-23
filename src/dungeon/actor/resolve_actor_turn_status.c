#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Updates the actor state, consumes completed counts, and dispatches its action. */
void resolve_actor_turn_status(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 old_count;

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }
    }
    if (actor->pending_turn_updates > 0) {
        old_count = (s8)((u8)actor->pending_turn_updates + 0);
        actor->target = 0;
        update_actor_status_and_mp(actor);
        if ((old_count != 0) && (actor->pending_turn_updates == 0)) {
            actor->hp -= 1;
        }
        if (actor->hp == 0) {
            g_dungeon_status.pending_display_owner = NODE_HEADER(actor);
            begin_actor_display_action(body, position, sprite, 0);
            return;
        }
    }
    if (actor->hp_delta != 0) {
        begin_ready_actor_directional_action(body, position, sprite, 0);
    }
}
