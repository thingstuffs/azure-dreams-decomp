#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"

#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "engine/graphics/select_sprite_entry_api.h"
#include "slus.h"
#include "sdk/libc.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/player/object.h"
#include "dungeon/level.h"
#include "dungeon/monster/beldo_large_frames.h"

struct ActorRecord; 
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/level/room_flags.h"
#include "shared/action_log_codes.h"


/* Updates dungeon actor actions, facing, and idle animations. */
/* Dispatches movement, attacks, and spells for four actor forms, with separate idle frames and timed idle
 * gestures. */
void update_multi_form_actor_control(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    ActorRecord *pose_actor;
    u16 distance;
    u8 *idle_table;
    u8 *pose2_table;
    u8 *pose3_table;
    s16 table_index;
    u8 *frame;
    u8 *next_table;
    u8 *current_table;
    s32 entity_flags;
    s32 action_id;
    s8 room_id;
    u16 action_flags;
    s16 pose2_idle_ticks;
    s16 pose2_anim_ticks;
    s16 pose3_idle_ticks;
    s16 pose3_anim_ticks;
    s32 inactive_pose;
    s32 flagged_pose;
    s32 anim_state;
    s32 active_pose;
    s32 action_pose;
    s32 idle_pose;
    u32 clear_mask;
    s32 state_changed;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = 0xE;
        advance_multi_form_turn_path(actor, position, sprite, entity);
        if (actor->tail.scratch.beldo_large.state != 1) {
            return;
        }
        actor->tail.scratch.beldo_large.pending_actions++;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
        return;
    }
    if (actor->tail.scratch.beldo_large.state == 1) {
        if (actor->tail.scratch.beldo_large.pending_actions != 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count = g_dungeon_status.activity_counts.parts.pending_action_count - actor->tail.scratch.beldo_large.pending_actions;
            actor->tail.scratch.beldo_large.pending_actions = 0;
        }
    }
    if (entity->mp == 0) {
        advance_actor_pending_action(actor, position, sprite, entity);
        inactive_pose = actor->tail.scratch.beldo_large.pose;
        switch (inactive_pose) {
        case 0xD:
            if (sprite->frameTable == beldo_large_frame_set_13 + 8) {
                return;
            }
            sprite->frameTable = beldo_large_frame_set_9 + 0x68;
            table_index = VIEW_DIRECTION(entity->facing);
            select_sprite_entry(sprite, beldo_large_frame_set_9[0x68 + table_index], 0);
            return;
        case 0xE:
            if (sprite->frameTable == beldo_large_frame_set_9 + 0x70) {
                return;
            }
            sprite->frameTable = beldo_large_frame_set_13;
            table_index = VIEW_DIRECTION(entity->facing);
            select_sprite_entry(sprite, beldo_large_frame_set_13[table_index], 0);
            return;
        case 0xF:
            if (sprite->frameTable == &beldo_large_frame_set_4) {
                return;
            }
            sprite->frameTable = beldo_large_frame_set_19 + 0xC0;
            table_index = VIEW_DIRECTION(entity->facing);
            select_sprite_entry(sprite, beldo_large_frame_set_19[0xC0 + table_index], 0);
            return;
        }
        return;
    }
    if (entity->flags1C & ACTOR_ASLEEP) {
        flagged_pose = actor->tail.scratch.beldo_large.pose;
        switch (flagged_pose) {
        case 0xD:
            if (sprite->frameTable != &beldo_large_frame_set_4) {
                break;
            }
            clear_mask = 0xFFFB0000U;
            state_changed = 1;
            actor->action_id = flagged_pose;
            goto commit_sleep_pose;
        case 0xE:
            if (sprite->frameTable == &beldo_large_frame_set_4) {
                goto select_sleep_pose;
            }
            break;
        case 0xF:
            if (sprite->frameTable != &beldo_large_frame_set_4) {
                break;
            }
select_sleep_pose:
            clear_mask = 0xFFFB0000U;
            actor->action_id = 0xD;
            state_changed = 1;
commit_sleep_pose:
            actor->action_phase = state_changed;
            actor->action_callback.handler = 0;
            entity->flags1C = (entity->flags1C & (clear_mask | 0xFFFFU));
            return;
        default:
            goto check_idle_state;
        }
        if (reset_actor_action_state(actor, position, sprite, beldo_large_frame_set_13) != 0) {
            return;
        }
    }
check_idle_state:
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        s16 idle_state;

        if (entity->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }
        idle_state = 0xE;
        anim_state = actor->action_id;
        if (anim_state != idle_state) {
            anim_state = actor->tail.scratch.beldo_large.pose;
            switch (anim_state) {
            case 0:
                if (sprite->frameTable != beldo_large_frame_set_2) {
                    sprite->frameTable = beldo_large_frame_set_2;
                    select_sprite_entry(sprite, beldo_large_frame_set_2[VIEW_DIRECTION(entity->facing)], 0);
                }
                break;
            case 1:
                if (sprite->frameTable != beldo_large_frame_set_5) {
                    sprite->frameTable = beldo_large_frame_set_5;
                    select_sprite_entry(sprite, beldo_large_frame_set_5[VIEW_DIRECTION(entity->facing)], 0);
                }
                break;
            case 2:
                if (sprite->frameTable != beldo_large_frame_set_1) {
                    sprite->frameTable = beldo_large_frame_set_1;
                    select_sprite_entry(sprite, beldo_large_frame_set_1[VIEW_DIRECTION(entity->facing)], 0);
                }
                break;
            case 3:
                if (sprite->frameTable != beldo_large_frame_set_3) {
                    sprite->frameTable = beldo_large_frame_set_3;
                    select_sprite_entry(sprite, beldo_large_frame_set_3[VIEW_DIRECTION(entity->facing)], 0);
                }
                break;
            }
            actor->action_id = 0xE;
            actor->action_count = 0;
            actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
        }
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (entity->hp_delta != 0) {
            active_pose = actor->tail.scratch.beldo_large.pose;
            switch (active_pose) {
            case 0:
                if (begin_ready_actor_directional_action(actor, position, sprite, beldo_large_frame_set_19) != 0) {
                    return;
                }
                break;
            case 1:
                if (begin_ready_actor_directional_action(actor, position, sprite, beldo_variant_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case 2:
                if (begin_ready_actor_directional_action(actor, position, sprite, beldo_mid_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case 3:
                if (begin_ready_actor_directional_action(actor, position, sprite, beldo_final_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            }
        }
        if (entity->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor, position, sprite, entity);
            update_multi_form_actor_movement(actor, position, sprite, entity);
            return;
        }
        if (can_entity_gain_level(entity) != 0) {
            if ((s32)g_dungeon_status.active_actor != entity) {
                return;
            }
            if (g_dungeon_status.pending_display_owner != 0) {
                return;
            }
            if ((s16) g_dungeon_status.activity_counts.parts.pending_action_count >= 2) {
                return;
            }
            if (g_dungeon_status.flags & TURN_PLAYER_STEP) {
                return;
            }
            entity->experience = 0;
            g_dungeon_status.active_actor = 0;
        }
    }
    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;
    if (entity->pending_turn_updates > 0) {
        if (entity->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            advance_actor_movement_step(actor, position, sprite, entity);
            return;
        }
        if (!(entity->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(entity, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
                run_beldo_large_action_script(actor, position, sprite);
                entity->movement_queue_state &= PATH_LENGTH_MASK;
                update_actor_status_and_mp(entity);
                entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            if (resolve_actor_movement_action(actor, position, sprite, 0) == 0) {
                return;
            }
            action_flags = entity->action_flags | ACTOR_ACTION_AUTOMATIC;
            entity->action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                advance_actor_movement_step(actor, position, sprite, entity);
                return;
            }
        }
        action_id = entity->action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_id) {
        case TURN_ACTION_ATTACK:
            if (try_actor_attack(actor, position, sprite, entity) != 0) {
                return;
            }
            start_actor_attack(actor, position, sprite, entity);
            return;
        case TURN_ACTION_SPECIAL:
            complete_actor_facing_action(actor, position, sprite, entity);
            return;
        case TURN_ACTION_SPECIAL_2:
            start_actor_directional_action(actor, position, sprite, entity);
            return;
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(entity);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            s32 angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
            ActorRecord *owner = primary_actor_record;
            entity->facing = angle;
            if (owner->action_id != 0x11) {
                update_actor_status_and_mp(entity);
                return;
            }
        }
        /* fallthrough */
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            action_pose = actor->tail.scratch.beldo_large.pose;
            switch (action_pose) {
            case 0:
                begin_actor_spell_action(actor, position, sprite, beldo_large_frame_set_6, &update_multi_form_actor_control);
                return;
            case 1:
                begin_actor_spell_action(actor, position, sprite, beldo_large_frame_set_17, &update_multi_form_actor_control);
                return;
            case 2:
                begin_actor_spell_action(actor, position, sprite, beldo_large_frame_set_18, &update_multi_form_actor_control);
                return;
            case 3:
                begin_actor_spell_action(actor, position, sprite, beldo_final_form_spell_direction_frames, &update_multi_form_actor_control);
                return;
            }
            return;
        default:
            advance_actor_movement_step(actor, position, sprite, entity);
            return;
        }
    }
    pose_actor = actor;
    entity_flags = entity->flags1C;
    if (!(entity_flags & ACTOR_PLAYER_SIDE)) {
        if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
            if (room_id < 0 || !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
                if (!(entity_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                    if (test_neighbor_position_relation(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                        entity->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                            sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &distance);
                    }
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
    if (entity->flags1C & ACTOR_PARALYZED) {
        return;
    }
    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        return;
    }
    idle_pose = pose_actor->tail.scratch.beldo_large.pose;
    switch (idle_pose) {
    case 0:
        next_table = beldo_large_frame_set_2;
        current_table = sprite->frameTable;
        if (current_table == next_table) {
            return;
        }
        sprite->frameTable = next_table;
        table_index = VIEW_DIRECTION(entity->facing);
        frame = table_index + next_table;
        select_sprite_entry(sprite, *frame, 0);
        return;
    case 1:
        current_table = sprite->frameTable;
        next_table = beldo_large_frame_set_5;
        if (current_table == next_table) {
            return;
        }
        sprite->frameTable = next_table;
        table_index = VIEW_DIRECTION(entity->facing);
        frame = table_index + next_table;
        select_sprite_entry(sprite, *frame, 0);
        return;
    case 2:
        pose2_table = sprite->frameTable;
        if (pose2_table != beldo_large_frame_set_1 && pose2_table != beldo_large_frame_set_12) {
            sprite->frameTable = beldo_large_frame_set_1;
            select_sprite_entry(sprite, beldo_large_frame_set_1[VIEW_DIRECTION(entity->facing)], 0);
            pose_actor->action_count = 0;
            pose_actor->action_work.parts.ticks = (rand() & 0x3F) + 0x3C;
        }
        if (pose2_table == beldo_large_frame_set_1 || sprite->frameTable == beldo_large_frame_set_1) {
            pose2_idle_ticks = pose_actor->action_count++;
            if (pose2_idle_ticks >= pose_actor->action_work.parts.ticks) {
                sprite->frameTable = beldo_large_frame_set_12;
                select_sprite_entry(sprite, beldo_large_frame_set_12[VIEW_DIRECTION(entity->facing)], 0);
                advance_sprite_animation_and_textures(sprite);
                pose_actor->action_count = 0;
            }
        }
        if (sprite->frameTable != beldo_large_frame_set_12) {
            return;
        }
        pose2_anim_ticks = pose_actor->action_count++;
        if (pose2_anim_ticks < 0x12) {
            return;
        }
        sprite->frameTable = beldo_large_frame_set_1;
        table_index = VIEW_DIRECTION(entity->facing);
        frame = table_index + beldo_large_frame_set_1;
        select_sprite_entry(sprite, *frame, 0);
        pose_actor->action_count = 0;
        pose_actor->action_work.parts.ticks = (rand() & 0x3F) + 0x3C;
        return;
    case 3:
        pose3_table = sprite->frameTable;
        idle_table = beldo_large_frame_set_3;
        if (pose3_table != idle_table && pose3_table != beldo_large_frame_set_9) {
            sprite->frameTable = idle_table;
            select_sprite_entry(sprite, idle_table[VIEW_DIRECTION(entity->facing)], 0);
            pose_actor->action_count = 0;
            pose_actor->action_work.parts.ticks = (rand() & 0x3F) + 0x3C;
        }
        if (pose3_table == idle_table || sprite->frameTable == idle_table) {
            pose3_idle_ticks = pose_actor->action_count++;
            if (pose3_idle_ticks >= pose_actor->action_work.parts.ticks) {
                sprite->frameTable = beldo_large_frame_set_9;
                select_sprite_entry(sprite, beldo_large_frame_set_9[VIEW_DIRECTION(entity->facing)], 0);
                advance_sprite_animation_and_textures(sprite);
                pose_actor->action_count = 0;
            }
        }
        if (sprite->frameTable != beldo_large_frame_set_9) {
            return;
        }
        pose3_anim_ticks = pose_actor->action_count++;
        if (pose3_anim_ticks < 0x12) {
            return;
        }
        sprite->frameTable = beldo_large_frame_set_3;
        table_index = VIEW_DIRECTION(entity->facing);
        frame = table_index + beldo_large_frame_set_3;
        select_sprite_entry(sprite, *frame, 0);
        pose_actor->action_count = 0;
        pose_actor->action_work.parts.ticks = (rand() & 0x3F) + 0x3C;
        return;
    }
}
