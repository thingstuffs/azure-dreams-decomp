#include "shared/entity.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"





/*
 * Claims an exclusive U-Boat action when dungeon activity allows it; otherwise selects
 * ACTOR_STATE_NO_OP.
 */
void begin_actor_exclusive_action(ActorRecord *entity, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, s32 unused_3, s32 requested_mode)
{
    s32 mode;
    s32 state_or_flags;
    ActorRecord *saved_entity = entity;
    u8 flags_71 = entity->movement_queue_state;
    s32 initial_mode = requested_mode;
    u16 raw_mode;

    flags_71 &= 0x7F;
    raw_mode = initial_mode;
    initial_mode = (s16)initial_mode;
    entity->movement_queue_state = flags_71;
    if (initial_mode != 2) {
        DungeonGlobalStatus *state = &g_dungeon_status;

        state_or_flags = state->flags;
        if (state_or_flags & 0x2000) {
            saved_entity->action_id = ACTOR_STATE_NO_OP;
            return;
        }
        if (state->active_actor != entity) {
            if (state->active_actor != 0 || state->pending_display_owner != 0 || (state_or_flags & 8)) {
                entity->action_id = ACTOR_STATE_NO_OP;
                return;
            }
        }
    } else {
        DungeonGlobalStatus *state = &g_dungeon_status;

        if ((state->flags & 0x2000) ||
            (s16)state->activity_counts.parts.pending_action_count != 0) {
            saved_entity->action_id = ACTOR_STATE_NO_OP;
            return;
        }
        state->activity_counts.parts.pending_action_count++;
    }

    mode = (s16)raw_mode;

    if (mode == 0) {
        DungeonGlobalStatus *state = &g_dungeon_status;
        state->activity_counts.parts.pending_action_count++;
    }
    entity->action_callback.handler = 0;
    entity->action_id = U_BOAT_STATE_LEAVE_AURA;
    entity->action_phase = 0;
    entity->action_timer = 0;
    entity->tail.scratch.u_boat.phase = 0;
    entity->tail.scratch.u_boat.step = 0;
    entity->tail.scratch.u_boat.substep = 0;
    entity->tail.scratch.u_boat.mode = raw_mode;
    if (mode == 0) {
        advance_status_timers(saved_entity);
        saved_entity->pending_turn_updates = saved_entity->pending_turn_updates - 1;
    }

}

