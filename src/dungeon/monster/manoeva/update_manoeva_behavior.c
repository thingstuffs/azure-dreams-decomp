#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/manoeva.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/manoeva_frames.h"

#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/grineut/path_motion.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/monster/manoeva/direction_frames.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"


/* Update dungeon actor behavior, facing, and directional animation. */
void update_manoeva_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data) {
    u32 dungeon_flags = g_dungeon_status.flags;
    s16 distance;
    s32 status_flags;
    s8 tile_index;
    s16 facing_angle;
    u16 action_flags;
    u8 *animation_table;
    ActorRecord *target_actor;

    if (dungeon_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_grineut_stored_path(body, position, sprite, actor_data);
        return;
    }

    if (actor_data->mp == 0) {
        advance_actor_pending_action(body, position, sprite, actor_data);
        if (sprite->frameTable == manoeva_sleep_frames) {
            return;
        }
        sprite->frameTable = manoeva_frame_set_3;
        select_sprite_entry(
            sprite,
            manoeva_frame_set_3[VIEW_DIRECTION(actor_data->facing)],
            0);
        return;
    }

    if (actor_data->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == manoeva_sleep_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor_data->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(body, position, sprite, manoeva_frame_set_3) != 0) {
            return;
        }
    }

    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) == 0) {
        if (actor_data->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor_data);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            if (sprite->frameTable != manoeva_frame_set_1) {
                sprite->frameTable = manoeva_frame_set_1;
                select_sprite_entry(
                    sprite,
                    manoeva_frame_set_1[VIEW_DIRECTION(actor_data->facing)],
                    0);
            }
            body->action_id = ACTOR_STATE_NO_OP;
        }

        body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);

        if (actor_data->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, manoeva_ready_action_frames) != 0) {
                return;
            }
        }

        if (actor_data->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor_data);
            func_801737B8(body, position, sprite, actor_data);
            return;
        }

        if (can_entity_gain_level(actor_data) != 0) {
            process_selected_actor_record(body, position, sprite, actor_data);
        }
    }

    tile_index = find_active_rect_containing_point(sprite->tile_x,
        sprite->tile_y);
    sprite->room_index = tile_index;

    if (actor_data->pending_turn_updates > 0) {
        if (actor_data->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            advance_actor_turn_path(body, position, sprite, actor_data);
            return;
        }
        action_flags = actor_data->action_flags;
        if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(
                        actor_data, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if ((s16)dispatch_actor_action_state(body, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor_data->action_flags | ACTOR_ACTION_AUTOMATIC;
            actor_data->action_flags = action_flags;
            if ((action_flags & ACTOR_ACTION_PENDING) == 0) {
                advance_actor_turn_path(body, position, sprite, actor_data);
                return;
            }
        }

        switch (actor_data->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
            if (try_dragon_attack(body, position, sprite, actor_data) != 0) {
                return;
            }
            begin_dragon_attack(body, position, sprite, actor_data);
            return;

        case TURN_ACTION_SPECIAL:
            if (!(actor_data->flags14 & ACTOR_STAND_IN)) {
                begin_manoeva_transform(body, position, sprite, actor_data);
                return;
            }
            begin_dragon_attack(body, position, sprite, actor_data);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            facing_angle = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
            target_actor = primary_actor_record;
            actor_data->facing = facing_angle;
            if (target_actor->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, manoeva_spell_direction_frames, manoeva_action_resume_address);
                return;
            }

        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor_data);
            return;

        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, manoeva_spell_direction_frames, manoeva_action_resume_address);
            return;

        case TURN_ACTION_MOVE:
        default:
            advance_actor_turn_path(body, position, sprite, actor_data);
            return;
        }
    }

    status_flags = actor_data->flags1C;
    if (!(status_flags & ACTOR_PLAYER_SIDE)) {
        if ((tile_index < 0) ||
            !(dungeon_rooms[tile_index].flags & ROOM_HOLY_BEAM)) {
            if (!(status_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor_data->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
                }
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    animation_table = manoeva_frame_set_1;
    if (sprite->frameTable == animation_table) {
        return;
    }
    sprite->frameTable = animation_table;
    select_sprite_entry(
        sprite,
        animation_table[VIEW_DIRECTION(actor_data->facing)],
        0);
}
