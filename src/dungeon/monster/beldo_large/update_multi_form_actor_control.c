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
#include "dungeon/actor/state_ids.h"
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
        actor->action_id = ACTOR_STATE_NO_OP;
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
    if (entity->creature.mp == 0) {
        begin_actor_out_of_mp(actor, position, sprite, entity);
        inactive_pose = actor->tail.scratch.beldo_large.pose;
        switch (inactive_pose) {
        case 0xD:
            if (sprite->frameTable == beldo_large_reset_direction_frames + 8) {
                return;
            }
            sprite->frameTable = beldo_final_form_idle_variant_direction_frames + 0x68;
            table_index = VIEW_DIRECTION(entity->creature.facing);
            select_sprite_entry(sprite, beldo_final_form_idle_variant_direction_frames[0x68 + table_index], 0);
            return;
        case 0xE:
            if (sprite->frameTable == beldo_final_form_idle_variant_direction_frames + 0x70) {
                return;
            }
            sprite->frameTable = beldo_large_reset_direction_frames;
            table_index = VIEW_DIRECTION(entity->creature.facing);
            select_sprite_entry(sprite, beldo_large_reset_direction_frames[table_index], 0);
            return;
        case 0xF:
            if (sprite->frameTable == &beldo_large_sleep_direction_frames) {
                return;
            }
            sprite->frameTable = beldo_initial_form_hurt_direction_frames + 0xC0;
            table_index = VIEW_DIRECTION(entity->creature.facing);
            select_sprite_entry(sprite, beldo_initial_form_hurt_direction_frames[0xC0 + table_index], 0);
            return;
        }
        return;
    }
    if (entity->creature.state_flags & ACTOR_ASLEEP) {
        flagged_pose = actor->tail.scratch.beldo_large.pose;
        switch (flagged_pose) {
        case 0xD:
            if (sprite->frameTable != &beldo_large_sleep_direction_frames) {
                break;
            }
            clear_mask = ~ACTOR_HOVERING & 0xFFFF0000U;
            state_changed = 1;
            actor->action_id = flagged_pose;
            goto commit_sleep_pose;
        case 0xE:
            if (sprite->frameTable == &beldo_large_sleep_direction_frames) {
                goto select_sleep_pose;
            }
            break;
        case 0xF:
            if (sprite->frameTable != &beldo_large_sleep_direction_frames) {
                break;
            }
select_sleep_pose:
            clear_mask = ~ACTOR_HOVERING & 0xFFFF0000U;
            actor->action_id = ACTOR_STATE_ASLEEP;
            state_changed = 1;
commit_sleep_pose:
            actor->action_phase = state_changed;
            actor->action_callback.handler = 0;
            entity->creature.state_flags &= (clear_mask | 0xFFFFU);
            return;
        default:
            goto check_idle_state;
        }
        if (try_begin_actor_sleep(actor, position, sprite, beldo_large_reset_direction_frames) != 0) {
            return;
        }
    }
check_idle_state:
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        s16 idle_state;

        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }
        idle_state = ACTOR_STATE_NO_OP;
        anim_state = actor->action_id;
        if (anim_state != idle_state) {
            anim_state = actor->tail.scratch.beldo_large.pose;
            switch (anim_state) {
            case BELDO_FORM_FIRST:
                if (sprite->frameTable != beldo_initial_form_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames, entity->creature.facing);
                }
                break;
            case BELDO_FORM_UNUSED:
                if (sprite->frameTable != beldo_variant_form_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, beldo_variant_form_direction_frames, entity->creature.facing);
                }
                break;
            case BELDO_FORM_SECOND:
                if (sprite->frameTable != beldo_mid_form_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, beldo_mid_form_direction_frames, entity->creature.facing);
                }
                break;
            case BELDO_FORM_THIRD:
                if (sprite->frameTable != beldo_final_form_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, beldo_final_form_direction_frames, entity->creature.facing);
                }
                break;
            }
            actor->action_id = ACTOR_STATE_NO_OP;
            actor->action_count = 0;
            actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
        }
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (entity->creature.hp_delta != 0) {
            active_pose = actor->tail.scratch.beldo_large.pose;
            switch (active_pose) {
            case BELDO_FORM_FIRST:
                if (apply_healing_or_begin_recoil(actor, position, sprite, beldo_initial_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case BELDO_FORM_UNUSED:
                if (apply_healing_or_begin_recoil(actor, position, sprite, beldo_variant_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case BELDO_FORM_SECOND:
                if (apply_healing_or_begin_recoil(actor, position, sprite, beldo_mid_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case BELDO_FORM_THIRD:
                if (apply_healing_or_begin_recoil(actor, position, sprite, beldo_final_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            }
        }
        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor, position, sprite, entity);
            update_multi_form_actor_movement(actor, position, sprite, entity);
            return;
        }
        if (can_entity_gain_level(entity) != 0) {
            if (g_dungeon_status.active_actor != entity) {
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
            entity->creature.experience = 0;
            g_dungeon_status.active_actor = 0;
        }
    }
    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;
    if (entity->creature.pending_turn_updates > 0) {
        if (entity->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            advance_actor_movement_step(actor, position, sprite, entity);
            return;
        }
        if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(entity, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
                run_beldo_large_action_script(actor, position, sprite);
                entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
                update_actor_status_and_mp(entity);
                entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            if (resolve_beldo_turn_choice(actor, position, sprite, 0) == 0) {
                return;
            }
            action_flags = entity->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            entity->creature.action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                advance_actor_movement_step(actor, position, sprite, entity);
                return;
            }
        }
        action_id = entity->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_id) {
        case TURN_ACTION_ATTACK:
            if (try_actor_attack(actor, position, sprite, entity) != 0) {
                return;
            }
            start_actor_attack(actor, position, sprite, entity);
            return;
        case TURN_ACTION_SPECIAL:
            begin_large_beldo_targeted_ribbons(actor, position, sprite, entity);
            return;
        case TURN_ACTION_SPECIAL_2:
            begin_large_beldo_ribbon_knockback(actor, position, sprite, entity);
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
            entity->creature.facing = angle;
            if (owner->action_id != ACTOR_STATE_ATTACK) {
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
            case BELDO_FORM_FIRST:
                begin_actor_spell_action(actor, position, sprite, beldo_initial_form_spell_direction_frames, &update_multi_form_actor_control);
                return;
            case BELDO_FORM_UNUSED:
                begin_actor_spell_action(actor, position, sprite, beldo_variant_form_spell_direction_frames, &update_multi_form_actor_control);
                return;
            case BELDO_FORM_SECOND:
                begin_actor_spell_action(actor, position, sprite, beldo_mid_form_spell_direction_frames, &update_multi_form_actor_control);
                return;
            case BELDO_FORM_THIRD:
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
    entity_flags = entity->creature.state_flags;
    if (!(entity_flags & ACTOR_PLAYER_SIDE)) {
        if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
            if (room_id < 0 || !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
                if (!(entity_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                    if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                        entity->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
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
    if (entity->creature.state_flags & ACTOR_PARALYZED) {
        return;
    }
    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        return;
    }
    idle_pose = pose_actor->tail.scratch.beldo_large.pose;
    switch (idle_pose) {
    case BELDO_FORM_FIRST:
        next_table = beldo_initial_form_direction_frames;
        current_table = sprite->frameTable;
        if (current_table == next_table) {
            return;
        }
        sprite->frameTable = next_table;
        table_index = VIEW_DIRECTION(entity->creature.facing);
        frame = table_index + next_table;
        select_sprite_entry(sprite, *frame, 0);
        return;
    case BELDO_FORM_UNUSED:
        current_table = sprite->frameTable;
        next_table = beldo_variant_form_direction_frames;
        if (current_table == next_table) {
            return;
        }
        sprite->frameTable = next_table;
        table_index = VIEW_DIRECTION(entity->creature.facing);
        frame = table_index + next_table;
        select_sprite_entry(sprite, *frame, 0);
        return;
    case BELDO_FORM_SECOND:
        pose2_table = sprite->frameTable;
        if (pose2_table != beldo_mid_form_direction_frames && pose2_table != beldo_mid_form_idle_variant_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_mid_form_direction_frames, entity->creature.facing);
            pose_actor->action_count = 0;
            pose_actor->action_work.parts.ticks = (rand() & 0x3F) + 0x3C;
        }
        if (pose2_table == beldo_mid_form_direction_frames || sprite->frameTable == beldo_mid_form_direction_frames) {
            pose2_idle_ticks = pose_actor->action_count++;
            if (pose2_idle_ticks >= pose_actor->action_work.parts.ticks) {
                SELECT_VIEW_FRAMES(sprite, beldo_mid_form_idle_variant_direction_frames, entity->creature.facing);
                advance_sprite_animation_and_textures(sprite);
                pose_actor->action_count = 0;
            }
        }
        if (sprite->frameTable != beldo_mid_form_idle_variant_direction_frames) {
            return;
        }
        pose2_anim_ticks = pose_actor->action_count++;
        if (pose2_anim_ticks < 0x12) {
            return;
        }
        sprite->frameTable = beldo_mid_form_direction_frames;
        table_index = VIEW_DIRECTION(entity->creature.facing);
        frame = table_index + beldo_mid_form_direction_frames;
        select_sprite_entry(sprite, *frame, 0);
        pose_actor->action_count = 0;
        pose_actor->action_work.parts.ticks = (rand() & 0x3F) + 0x3C;
        return;
    case BELDO_FORM_THIRD:
        pose3_table = sprite->frameTable;
        idle_table = beldo_final_form_direction_frames;
        if (pose3_table != idle_table && pose3_table != beldo_final_form_idle_variant_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, idle_table, entity->creature.facing);
            pose_actor->action_count = 0;
            pose_actor->action_work.parts.ticks = (rand() & 0x3F) + 0x3C;
        }
        if (pose3_table == idle_table || sprite->frameTable == idle_table) {
            pose3_idle_ticks = pose_actor->action_count++;
            if (pose3_idle_ticks >= pose_actor->action_work.parts.ticks) {
                SELECT_VIEW_FRAMES(sprite, beldo_final_form_idle_variant_direction_frames, entity->creature.facing);
                advance_sprite_animation_and_textures(sprite);
                pose_actor->action_count = 0;
            }
        }
        if (sprite->frameTable != beldo_final_form_idle_variant_direction_frames) {
            return;
        }
        pose3_anim_ticks = pose_actor->action_count++;
        if (pose3_anim_ticks < 0x12) {
            return;
        }
        sprite->frameTable = beldo_final_form_direction_frames;
        table_index = VIEW_DIRECTION(entity->creature.facing);
        frame = table_index + beldo_final_form_direction_frames;
        select_sprite_entry(sprite, *frame, 0);
        pose_actor->action_count = 0;
        pose_actor->action_work.parts.ticks = (rand() & 0x3F) + 0x3C;
        return;
    }
}
