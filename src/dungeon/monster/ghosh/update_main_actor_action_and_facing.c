#include "dungeon/item.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/game_state.h"
#include "dungeon/level/tile.h"
#include "engine/graphics.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"

#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/ghosh_frames.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "shared/action_log_codes.h"
struct ActorRecord;

/* Update the actor's dungeon action, animation, and facing direction. */
void update_main_actor_action_and_facing(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 target_distance;
    s32 entity_flags;
    s32 override_flag;
    s16 target_angle;
    s32 action_id;
    s8 tile_index;
    u16 action_flags;
    s32 flag_mask_hi;
    DungeonRoom *tile_table;
    DungeonRoom *tile_entry;
    ActorRecord *active_actor;
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_entity_along_path(actor, position, sprite, entity);
        return;
    }
    if (entity->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == ghosh_frame_set_12) {
            flag_mask_hi = 0xFFFB0000;
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            entity->flags1C &= flag_mask_hi | 0xFFFF;
            return;
        }
        if (reset_actor_action_state(actor, position, sprite, ghosh_sleep_enter_direction_frames) != 0) {
            return;
        }
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        override_flag = entity->flags1C & ACTOR_PUSH_PENDING;
        if (override_flag) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }
        if (actor->action_id != ACTOR_STATE_NO_OP) {
            if (actor->tail.scratch.ghosh.phase == 0) {
                if (sprite->frameTable != ghosh_frame_set_3) {
                    sprite->frameTable = ghosh_frame_set_3;
                    select_sprite_entry(sprite, ghosh_frame_set_3[VIEW_DIRECTION(entity->facing)], 0);
                }
            } else {
                if (sprite->frameTable != ghosh_frame_set_4) {
                    sprite->frameTable = ghosh_frame_set_4;
                    select_sprite_entry(sprite, ghosh_frame_set_4[VIEW_DIRECTION(entity->facing)], 0);
                }
            }
            actor->action_id = ACTOR_STATE_NO_OP;
        }
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->tail.scratch.ghosh.progress.parts.mode == 0) {
            if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
                if (entity->hp_delta != 0) {
                    if (begin_ready_actor_directional_action(actor, position, sprite, ghosh_ready_action_frames) != 0) {
                        return;
                    }
                }
            } else {
                if (entity->hp_delta != 0) {
                    if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
                        *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
                    }
                }
            }
        } else {
            if (entity->hp_delta != 0) {
                if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
                    *(s32 *)&g_dungeon_status.pending_display_owner &= ~DISPLAY_OWNER_BUSY;
                }
            }
        }
        if (entity->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor, position, sprite, entity);
            finish_actor_parent_motion(actor, position, sprite, entity);
            sprite->frameTable = ghosh_frame_set_3;
            select_sprite_entry(sprite, ghosh_frame_set_3[VIEW_DIRECTION(entity->facing)], 0);
            actor->height_offset.value = 0;
            return;
        }
        if (can_entity_gain_level(entity) != 0) {
            entity->experience = 0;
            g_dungeon_status.active_actor = 0;
        }
    }
    tile_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = tile_index;
    if (entity->pending_turn_updates > 0) {
        if (entity->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y)) {
            advance_actor_path(actor, position, sprite, entity);
            return;
        }
        if (!(entity->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(entity, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
                execute_actor_script_command(actor, position, (sprite));
                entity->movement_queue_state &= PATH_LENGTH_MASK;
                update_actor_status_and_mp(entity);
                entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            if (dispatch_actor_action_phase(actor, position, sprite, 0) == 0) {
                return;
            }
            action_flags = entity->action_flags | ACTOR_ACTION_AUTOMATIC;
            entity->action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                advance_actor_path(actor, position, sprite, entity);
                return;
            }
        }
        action_id = entity->action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_id) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (begin_ghosh_front_attack(actor, position, sprite, entity) != 0) {
                return;
            }
            begin_ghosh_directional_attack(actor, position, sprite, entity);
            return;
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(entity);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                reference_tile_object.tile_y, &target_distance);
            active_actor = primary_actor_record;
            entity->facing = target_angle;
            if (active_actor->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(entity);
                return;
            }
            /* Fall through to install the action handler. */
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(actor, position, sprite, ghosh_spell_direction_frames, ghosh_action_resume_address);
            return;
        case TURN_ACTION_MOVE:
        default:
            advance_actor_path(actor, position, sprite, entity);
            return;
        }
    }
    entity_flags = entity->flags1C;
    if (entity_flags & ACTOR_PLAYER_SIDE) {
        return;
    }
    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        return;
    }
    if (tile_index >= 0) {
        tile_table = dungeon_rooms;
        tile_entry = &tile_table[tile_index];
        if (tile_entry->flags & ROOM_HOLY_BEAM) {
            return;
        }
    }
    if (entity_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) {
        return;
    }
    if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) == 0) {
        return;
    }
    entity->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
        reference_tile_object.tile_y, &target_distance);
}
