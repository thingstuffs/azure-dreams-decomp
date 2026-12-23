#include "common.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"



/* Update actor state and dungeon count, or dispatch special handling. */
s32 advance_actor_pending_action(ActorRecord *actor_state, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    if (g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
        actor_state->action_id = ACTOR_STATE_NO_OP;
        return 0;
    }
    if (actor->flags14 & ACTOR_STAND_IN) {
        begin_actor_flagged_action(actor_state, position, sprite, actor);
        return 1;
    }
    if (!(actor->flags1C & ACTOR_MP_EMPTY)) {
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
    actor_state->action_id = ACTOR_STATE_OUT_OF_MP;
    actor_state->action_phase = 0;
    actor_state->action_callback.handler = 0;
    actor_state->action_state_flags &= ~ACTION_NO_GRAVITY;
    *(s16 *)&actor->mp_fraction = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    actor->flags1C = (actor->flags1C | ACTOR_MP_EMPTY) & ~ACTOR_HOVERING;
    sprite->flags |= SPRITE_ANIM_DONE;
    return 1;
}
