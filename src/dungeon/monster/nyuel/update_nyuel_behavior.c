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

/* Chooses Nyuel's movement, attacks and spells on its turns and reacts to being hit, pushed or lifted; when Nyuel
 * enters the asleep state, its sprite is darkened. */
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
        begin_monster_path_step_or_hop(entity, position, sprite, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(entity, position, sprite, actor);
        if (sprite->frameTable == &nyuel_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, nyuel_frame_set_3, actor->creature.facing);
        return;
    }
    state_flags = actor->creature.state_flags;
    if (state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == &nyuel_sleep_direction_frames) {
            entity->action_id = ACTOR_STATE_ASLEEP;
            entity->action_phase = ACTOR_REST_WAIT;
            entity->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x40;
            return;
        }
        if (try_begin_actor_sleep(entity, position, sprite, &nyuel_frame_set_3) == 0) {
            return;
        }
        actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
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
            if (sprite->frameTable != nyuel_idle_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, nyuel_idle_direction_frames, actor->creature.facing);
            }
            entity->action_id = idle_mode;
        }
        entity->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(entity, position, sprite, nyuel_hurt_direction_frames) != 0) {
                return;
            }
        }
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(entity, position, sprite, actor);
            func_801737C4(entity, position, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0) {
            if (apply_pending_actor_level_up(entity, position, sprite, actor) != 0) {
                wait_to_begin_monster_replacement(entity, position, sprite, actor);
            }
        }
    }
    terrain_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = terrain_index;
    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_monster_move_reaiming_while_pending(entity, position, sprite, actor);
            return;
        }
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_monster_turn_choice(entity, position, sprite, 0) == 0) {
                return;
            }
            action_flags = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action_flags;
            if (!(action_flags & ACTOR_ACTION_PENDING)) {
                choose_monster_move_reaiming_while_pending(entity, position, sprite, actor);
                return;
            }
        }
        action_id = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_id) {
        case TURN_ACTION_ATTACK:
        case TURN_ACTION_SPECIAL:
            if (try_begin_monster_front_attack(entity, position, sprite, actor) != 0) {
                return;
            }
            try_begin_monster_attack(entity, position, sprite, actor);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            target_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
            reference_entity = primary_actor_record;
            actor->creature.facing = target_angle;
            if (reference_entity->action_id == ACTOR_STATE_ATTACK) {
                resume_handler = update_nyuel_behavior;
                begin_actor_spell_action(entity, position, sprite, &nyuel_spell_direction_frames, resume_handler);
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
            begin_actor_spell_action(entity, position, sprite, &nyuel_spell_direction_frames, resume_handler);
            return;
        case TURN_ACTION_MOVE:
        default:
            choose_monster_move_reaiming_while_pending(entity, position, sprite, actor);
            return;
        }
    }
    idle_flags = actor->creature.state_flags;
    if (!(idle_flags & ACTOR_PLAYER_SIDE)) {
        if (terrain_index < 0 || !(dungeon_rooms[terrain_index].flags & ROOM_HOLY_BEAM)) {
            if (!(idle_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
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
    if (sprite->frameTable == nyuel_idle_direction_frames) {
        return;
    }
    SELECT_VIEW_FRAMES(sprite, nyuel_idle_direction_frames, actor->creature.facing);
}
