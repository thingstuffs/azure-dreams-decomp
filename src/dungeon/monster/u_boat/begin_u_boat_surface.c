#include "shared/entity.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"





/* Starts to bring a submerged U-Boat up, or selects ACTOR_STATE_NO_OP while another action holds the dungeon.
 * requested_mode: 0 the surfacing is the whole action, 1 the ordered action follows, 2 a combined action follows. */
void begin_u_boat_surface(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, s32 unused_3, s32 requested_mode)
{
    s32 mode;
    s32 state_or_flags;
    ActorRecord *saved_entity = entity;
    u8 queue_state = entity->creature.movement_queue_state;
    s32 initial_mode = requested_mode;
    s16 raw_mode;

    queue_state &= PATH_LENGTH_MASK;
    raw_mode = initial_mode;
    initial_mode = (s16)initial_mode;
    entity->creature.movement_queue_state = queue_state;
    if (initial_mode != U_BOAT_SURFACE_FOR_COMBINED) {
        DungeonGlobalStatus *dungeon_status = &g_dungeon_status;

        state_or_flags = dungeon_status->flags;
        if (state_or_flags & TURN_ACTORS_CHOOSE) {
            saved_entity->action_id = ACTOR_STATE_NO_OP;
            return;
        }
        if (dungeon_status->active_actor != entity) {
            if (dungeon_status->active_actor != 0 || dungeon_status->pending_display_owner != 0 || (state_or_flags & TURN_PLAYER_STEP)) {
                entity->action_id = ACTOR_STATE_NO_OP;
                return;
            }
        }
    } else {
        DungeonGlobalStatus *dungeon_status = &g_dungeon_status;

        if ((dungeon_status->flags & TURN_ACTORS_CHOOSE) ||
            (s16)dungeon_status->activity_counts.parts.pending_action_count != 0) {
            saved_entity->action_id = ACTOR_STATE_NO_OP;
            return;
        }
        dungeon_status->activity_counts.parts.pending_action_count++;
    }

    mode = raw_mode;

    if (mode == U_BOAT_SURFACE_ONLY) {
        DungeonGlobalStatus *dungeon_status = &g_dungeon_status;
        dungeon_status->activity_counts.parts.pending_action_count++;
    }
    entity->action_callback.handler = 0;
    entity->action_id = U_BOAT_STATE_SURFACE;
    entity->action_phase = 0;
    entity->action_timer = 0;
    entity->tail.scratch.u_boat.phase = 0;
    entity->tail.scratch.u_boat.step = U_BOAT_RISE_BEGIN;
    entity->tail.scratch.u_boat.substep = 0;
    entity->tail.scratch.u_boat.mode = raw_mode;
    if (mode == U_BOAT_SURFACE_ONLY) {
        advance_status_timers(saved_entity);
        saved_entity->creature.pending_turn_updates = saved_entity->creature.pending_turn_updates - 1;
    }

}

