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
#include "dungeon/monster/dragon/transition_effect.h"
struct ActorRecord;

/* Run Ghosh's behavior: movement, sleep and hit reactions, and on its turn an attack, spell, wait or path step. */
void update_main_actor_action_and_facing(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity) {
    u16 facing_flags;
    s32 entity_flags;
    s32 push_pending;
    s16 target_angle;
    s32 turn_action_code;
    s8 room_index;
    u16 action_flags;
    DungeonRoom *rooms;
    DungeonRoom *room;
    ActorRecord *primary_actor;
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_entity_along_path(actor, position, sprite, entity);
        return;
    }
    if (entity->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == ghosh_sleep_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            entity->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(actor, position, sprite, ghosh_sleep_enter_direction_frames) != 0) {
            return;
        }
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        push_pending = entity->creature.state_flags & ACTOR_PUSH_PENDING;
        if (push_pending) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }
        if (actor->action_id != ACTOR_STATE_NO_OP) {
            if (actor->tail.scratch.ghosh.phase == GHOSH_INITIAL_STANCE) {
                if (sprite->frameTable != ghosh_idle_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, ghosh_idle_direction_frames, entity->creature.facing);
                }
            } else {
                if (sprite->frameTable != ghosh_post_scene_idle_direction_frames) {
                    SELECT_VIEW_FRAMES(sprite, ghosh_post_scene_idle_direction_frames, entity->creature.facing);
                }
            }
            actor->action_id = ACTOR_STATE_NO_OP;
        }
        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->tail.scratch.ghosh.mode == GHOSH_END_NOT_PENDING) {
            if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
                if (entity->creature.hp_delta != 0) {
                    if (apply_healing_or_begin_recoil(actor, position, sprite, ghosh_hurt_direction_frames) != 0) {
                        return;
                    }
                }
            } else {
                if (entity->creature.hp_delta != 0) {
                    if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
                        g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
                    }
                }
            }
        } else {
            if (entity->creature.hp_delta != 0) {
                if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity)) {
                    g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
                }
            }
        }
        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor, position, sprite, entity);
            finish_actor_parent_motion(actor, position, sprite, entity);
            SELECT_VIEW_FRAMES(sprite, ghosh_idle_direction_frames, entity->creature.facing);
            actor->height_offset.value = 0;
            return;
        }
        if (can_entity_gain_level(entity) != 0) {
            entity->creature.experience = 0;
            g_dungeon_status.active_actor = 0;
        }
    }
    room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_index;
    if (entity->creature.pending_turn_updates > 0) {
        if (entity->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(entity);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x &&
            sprite->tile_y == reference_tile_object.tile_y)) {
            advance_actor_path(actor, position, sprite, entity);
            return;
        }
        if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(entity, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
                execute_actor_script_command(actor, position, (sprite));
                entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
                update_actor_status_and_mp(entity);
                entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
                return;
            }
            if (resolve_ghosh_turn_choice(actor, position, sprite, 0) == 0) {
                return;
            }
            action_flags = entity->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            entity->creature.action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                advance_actor_path(actor, position, sprite, entity);
                return;
            }
        }
        turn_action_code = entity->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (turn_action_code) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (begin_ghosh_front_attack(actor, position, sprite, entity) != MONSTER_ATTACK_REJECTED) {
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
                reference_tile_object.tile_y, &facing_flags);
            primary_actor = primary_actor_record;
            entity->creature.facing = target_angle;
            if (primary_actor->action_id != ACTOR_STATE_ATTACK) {
                update_actor_status_and_mp(entity);
                return;
            }
            /* When the player attacks, go on to the spell. */
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(actor, position, sprite, ghosh_spell_direction_frames, update_main_actor_action_and_facing);
            return;
        case TURN_ACTION_MOVE:
        default:
            advance_actor_path(actor, position, sprite, entity);
            return;
        }
    }
    entity_flags = entity->creature.state_flags;
    if (entity_flags & ACTOR_PLAYER_SIDE) {
        return;
    }
    if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
        return;
    }
    if (room_index >= 0) {
        rooms = dungeon_rooms;
        room = &rooms[room_index];
        if (room->flags & ROOM_HOLY_BEAM) {
            return;
        }
    }
    if (entity_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) {
        return;
    }
    if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y) == 0) {
        return;
    }
    entity->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
        reference_tile_object.tile_y, &facing_flags);
}
