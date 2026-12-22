#include "shared/actor_status_ids.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect/shade.h"
#include "dungeon/player/object.h"
#include "engine/entity.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/u_boat.h"

struct ActorRecord;

/* Reset action state and decrement the actor counter when the checks pass. */
void finish_actor_effect_action(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    actor->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && try_claim_dungeon_action_slot(actor) == 0 &&
        try_claim_dungeon_action_slot(actor) == 0) {
        if (set_or_clear_actor_status_slot(actor, STATUS_NO_TILE_OCCUPANCY, 0) < 0) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        body->action_callback.handler = 0;
        body->action_id = U_BOAT_STATE_ENTER_AURA;
        body->action_phase = 0;
        body->action_timer = 0;
        body->tail.scratch.u_boat.phase = 0;
        body->tail.scratch.u_boat.step = 0;
        body->tail.scratch.u_boat.substep = 0;
        actor->flags1C &= ~ACTOR_HOVERING;
        body->action_state_flags |= 8;
        clear_slots_of_type(actor, STATUS_POISON);
        advance_status_timers(actor);
        actor->pending_turn_updates -= 1;
    }
}
