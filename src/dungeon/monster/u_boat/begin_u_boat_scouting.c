#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/player/object.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/floor_flags.h"

/* Starts the scouting once the action slot is free: ends the hovering and counts one turn down. */
void begin_u_boat_scouting(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                           ActorRecord *actor) {

    actor->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
        try_claim_dungeon_action_slot(actor) == 0 &&
        try_claim_dungeon_action_slot(actor) == 0) {
        body->action_callback.handler = NULL;
        body->action_id = U_BOAT_STATE_SCOUT;
        body->action_phase = U_BOAT_SCOUTING_SINK;
        body->action_timer = 0;
        body->tail.scratch.u_boat.phase = U_BOAT_WALL_SEARCH;
        body->tail.scratch.u_boat.step = U_BOAT_SEARCH_SCAN;
        body->tail.scratch.u_boat.substep = U_BOAT_SCAN_CHECK;
        actor->creature.state_flags &= ~ACTOR_HOVERING;
        dungeon_floor_flags |= FLOOR_CAMERA_REFRESH;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates -= 1;
    }
}
