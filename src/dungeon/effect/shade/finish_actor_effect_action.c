#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/shade.h"
#include "dungeon/player/object.h"
#include "engine/entity.h"
#include "shared/actor_action_flags.h"

struct ActorRecord;

/* Reset action state and decrement the actor counter when the checks pass. */
void finish_actor_effect_action(ActorRecord *action_state, ObjectPosition *unused_1, SpriteFrameState *unused_2, ActorRecord *actor) {
    actor->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && (try_claim_dungeon_action_slot(actor) << 0x10) == 0 &&
        (try_claim_dungeon_action_slot(actor) << 0x10) == 0) {
        if ((set_or_clear_actor_status_slot(actor, STATUS_NO_TILE_OCCUPANCY, 0) << 0x10) < 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        action_state->unk_8C.handler = 0;
        action_state->action_id = 0x18;
        action_state->action_phase = 0;
        action_state->action_timer = 0;
        action_state->tail.scratch.u_boat.phase = 0;
        action_state->tail.scratch.u_boat.step = 0;
        action_state->tail.scratch.u_boat.substep = 0;
        actor->flags1C &= 0xFFFBFFFF;
        action_state->action_state_flags |= 8;
        clear_slots_of_type(actor, STATUS_POISON);
        advance_status_timers(actor);
        actor->pending_turn_updates -= 1;
    }
}
