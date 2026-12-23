#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/beldo_frames.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/action_log_codes.h"


/* Updates object animation, dispatches its action, and adjusts its facing. */
/* Dispatches Beldo's movement and spells, replays stored commands in scripted mode, and maintains idle
 * animation and facing. */
void update_beldo_turn_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *part, ActorRecord *actor) {
    u32 entry_status = g_dungeon_status.flags;
    s32 state_flags;
    s32 query_result;
    s32 action_kind;
    s32 jump_index;
    s32 entry_index;
    s16 distance;
    void *callback_state;

    if (entry_status & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_queued_movement_step(body, motion, part, actor);
        return;
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (part->frameTable == beldo_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = 1;
            body->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, motion, part, beldo_frame_set_2) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, motion, part, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }
        if (part->frameTable != beldo_frame_set_1) {
            part->frameTable = beldo_frame_set_1;
            select_sprite_entry(
                part,
                beldo_frame_set_1[VIEW_DIRECTION(actor->facing)],
                0);
            part->frame_ticks = 1;
            body->action_work.parts.high = 0;
            body->action_count = 0;
        }

        actor->flags1C |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, motion, part, beldo_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            u16 previous_amount;
            u16 pending_amount;

            begin_actor_move_to_target_facing(body, motion, part, actor);
            previous_amount = body->height_offset.parts.high;
            pending_amount = body->action_work.parts.high;
            body->action_work.parts.high = 0;
            body->action_count = 0;
            body->height_offset.parts.high = previous_amount - pending_amount;
            func_801736B8(body, motion, part, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(body, motion, part, actor);
        }
    }

    query_result = find_active_rect_containing_point(part->tile_x, part->tile_y);
    part->room_index = query_result;

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }

        if ((part->tile_x == reference_tile_object.tile_x && part->tile_y == reference_tile_object.tile_y)) {
            func_80171BE0(body, motion, part, actor);
            return;
        }

        if ((actor->action_flags & ACTOR_ACTION_PENDING) == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(
                        actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }

            if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
                u8 callback_flags;

                replay_actor_direction_commands(body, motion, part);
                callback_flags = actor->movement_queue_state;
                callback_state = actor;
                callback_flags &= PATH_LENGTH_MASK;
                actor->movement_queue_state = callback_flags;
                update_actor_status_and_mp(callback_state);
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }

            if (relink_hikewne_path(body, motion, part, 0) == 0) {
                return;
            }
            actor->action_flags |= ACTOR_ACTION_AUTOMATIC;
            if ((actor->action_flags & ACTOR_ACTION_PENDING) == 0) {
                func_80171BE0(body, motion, part, actor);
                return;
            }
        }

        action_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
        jump_index = action_kind - 1;
        switch (jump_index) {
        case TURN_ACTION_WAIT - 1:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_COMBINED_1 - 1:
        case TURN_ACTION_COMBINED_2 - 1:
        case TURN_ACTION_COMBINED_3 - 1:
        case TURN_ACTION_ATTACK - 1:
        case TURN_ACTION_SPECIAL - 1:
            callback_state = actor;
            body->action_callback.handler = update_beldo_turn_action;
            update_actor_status_and_mp(callback_state);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;

        case TURN_ACTION_ABILITY_1 - 1:
        case TURN_ACTION_ABILITY_2 - 1:
        case TURN_ACTION_ABILITY_3 - 1:
            begin_actor_spell_action(body, motion, part, 0, update_beldo_turn_action);
            return;

        case TURN_ACTION_UNUSED - 1:
        case TURN_ACTION_SPECIAL_2 - 1:
        case TURN_ACTION_MOVE - 1:
        default:
            func_80171BE0(body, motion, part, actor);
            return;
        }
    }

    state_flags = actor->flags1C;
    if ((state_flags & ACTOR_PLAYER_SIDE) == 0) {
        entry_index = (s8)query_result;
        if (entry_index >= 0 && (dungeon_rooms[entry_index].flags & ROOM_HOLY_BEAM)) {
            return;
        }
        if ((state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) == 0) {
            if (test_neighbor_position_relation(
                    part->tile_x, part->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                query_result = get_rounded_facing_and_rounding_flag(
                    part->tile_x, part->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
                actor->facing = query_result;
            }
        }
    }
}
