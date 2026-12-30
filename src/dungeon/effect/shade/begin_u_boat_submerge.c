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

/* Tries to start U-Boat's dive: gives up its tile, ends hovering and any poison and counts one turn down. If the
 * tile cannot be given up, drops the action. */
void begin_u_boat_submerge(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                           ActorRecord *actor) {
    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && try_claim_dungeon_action_slot(actor) == 0 &&
        try_claim_dungeon_action_slot(actor) == 0) {
        if (set_or_clear_actor_status_slot(actor, STATUS_NO_TILE_OCCUPANCY, 0) < 0) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
        body->action_callback.handler = NULL;
        body->action_id = U_BOAT_STATE_SUBMERGE;
        body->action_phase = 0;
        body->action_timer = 0;
        body->tail.scratch.u_boat.phase = 0;
        body->tail.scratch.u_boat.step = 0;
        body->tail.scratch.u_boat.substep = 0;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        end_actor_status_effects(actor, STATUS_POISON);
        advance_status_timers(actor);
        actor->creature.pending_turn_updates -= 1;
    }
}
