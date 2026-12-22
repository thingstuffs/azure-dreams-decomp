#include "common.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status_flags.h"



/* Update actor state and dungeon count, or dispatch special handling. */
s32 advance_actor_pending_action(ActorRecord *actor_state, ObjectPosition *action, SpriteFrameState *status, ActorRecord *actor) {

    actor->movement_queue_state &= 0x7F;
    if (g_dungeon_status.flags & 0x2008) {
        actor_state->action_id = 0xE;
        return 0;
    }
    if (actor->flags14 & 0x20000000) {
        begin_actor_flagged_action(actor_state, action, status, actor);
        return 1;
    }
    if (!(actor->flags1C & ACTOR_MP_EMPTY)) {
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    }
    actor_state->action_id = 5;
    actor_state->action_phase = 0;
    actor_state->unk_8C.handler = 0;
    actor_state->action_state_flags &= 0xFFF7;
    *(s16 *)&actor->mp_fraction = 0;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    actor->flags1C = (actor->flags1C | ACTOR_MP_EMPTY) & 0xFFFBFFFF;
    status->flags |= SPRITE_ANIM_DONE;
    return 1;
}
