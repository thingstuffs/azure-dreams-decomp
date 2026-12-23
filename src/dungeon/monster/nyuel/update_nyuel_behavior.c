#include "dungeon/monster/kewne.h"
#include "dungeon/monster/grineut/path_motion.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/nyuel.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/kid.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/nyuel_frames.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

/* Updates entity actions, facing, and animation from state and terrain. */
/* Selects Nyuel's movement, attacks, spells, and turn processing, dimming its status sprite when its
 * callback is cleared. */
void update_nyuel_behavior(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 direction_aux;
    ActorActionHandler resume_handler;
    ActorRecord *reference_entity;
    s16 target_angle;
    s32 idle_flags;
    s32 action_id;
    s32 state_flags;
    s8 terrain_index;
    u8 current_mode;
    u16 action_flags;
    u32 idle_mode;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        entity->action_id = ACTOR_STATE_NO_OP;
        advance_grineut_stored_path(entity, position, sprite, actor);
        return;
    }
    if (actor->mp == 0) {
        advance_actor_pending_action(entity, position, sprite, actor);
        if (sprite->frameTable == &nyuel_frame_set_1) {
            return;
        }
        sprite->frameTable = nyuel_frame_set_3;
        select_sprite_entry(sprite, nyuel_frame_set_3[VIEW_DIRECTION(actor->facing)], 0);
        return;
    }
    state_flags = actor->flags1C;
    if (state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == &nyuel_frame_set_1) {
            entity->action_id = ACTOR_STATE_ASLEEP;
            entity->action_phase = ACTOR_REST_WAIT;
            entity->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
            return;
        }
        if (reset_actor_action_state(entity, position, sprite, &nyuel_frame_set_3) == 0) {
            return;
        }
        actor->flags1C |= ACTOR_NO_STATUS_TINT;
        return;
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(entity, position, sprite, actor);
            return;
        }
        current_mode = entity->action_id;
        idle_mode = ACTOR_STATE_NO_OP;
        if (current_mode != idle_mode) {
            if (sprite->frameTable != nyuel_frame_set_2) {
                sprite->frameTable = nyuel_frame_set_2;
                select_sprite_entry(sprite, nyuel_frame_set_2[VIEW_DIRECTION(actor->facing)], 0);
            }
            entity->action_id = idle_mode;
        }
        entity->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(entity, position, sprite, nyuel_frame_set_11) != 0) {
                return;
            }
        }
        if (actor->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(entity, position, sprite, actor);
            func_801737C4(entity, position, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0) {
            if (process_selected_actor_record(entity, position, sprite, actor) != 0) {
                wait_for_kid_action_slot(entity, position, sprite, actor);
            }
        }
    }
    terrain_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = terrain_index;
    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            update_actor_movement_and_tile_position(entity, position, sprite, actor);
            return;
        }
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_hikewne_path(entity, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                update_actor_movement_and_tile_position(entity, position, sprite, actor);
                return;
            }
        }
        action_id = actor->action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_id) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (check_movement_and_initialize_action(entity, position, sprite, actor) != 0) {
                return;
            }
            start_directional_animation_if_allowed(entity, position, sprite, actor);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
            reference_entity = primary_actor_record;
            actor->facing = target_angle;
            if (reference_entity->action_id == ACTOR_STATE_ATTACK) {
                resume_handler = update_nyuel_behavior;
                begin_actor_spell_action(entity, position, sprite, &nyuel_frame_set_12, resume_handler);
                return;
            }
        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            resume_handler = update_nyuel_behavior;
            begin_actor_spell_action(entity, position, sprite, &nyuel_frame_set_12, resume_handler);
            return;
        case TURN_ACTION_MOVE:
        default:
            update_actor_movement_and_tile_position(entity, position, sprite, actor);
            return;
        }
    }
    idle_flags = actor->flags1C;
    if (!(idle_flags & ACTOR_PLAYER_SIDE)) {
        if (terrain_index < 0 || !(dungeon_rooms[terrain_index].flags & ROOM_HOLY_BEAM)) {
            if (!(idle_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
                }
            }
        }
    }
check_sprite_update:
    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    if (sprite->frameTable == nyuel_frame_set_2) {
        return;
    }
    sprite->frameTable = nyuel_frame_set_2;
    select_sprite_entry(sprite, nyuel_frame_set_2[VIEW_DIRECTION(actor->facing)], 0);
}
