#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/action_entries.h"
#include "dungeon/item.h"
#include "shared/object_node.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/motion.h"
#include "dungeon.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/player/object.h"
#include "dungeon/modules.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/garuda_frames.h"

#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/garuda/direction_frames.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/callback.h"
#include "dungeon/monster/garuda/actor_status_events_g00019.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "shared/monster_ids.h"

/* Update creature animation and dispatch its dungeon action. */
void dispatch_garuda_actions(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite_arg, ActorRecord *actor) {
    u16 direction_aux;
    s8 room_id;
    u16 action;
    SpriteFrameState *sprite;
    u32 dungeon_flags = g_dungeon_status.flags;
    if (dungeon_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_stored_entity_path(body, position, sprite_arg, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        u8 *anim_table;
        begin_actor_out_of_mp(body, position, sprite_arg, actor);
        if (sprite_arg->frameTable == garuda_sleep_direction_frames) {
            return;
        }
        anim_table = garuda_reset_direction_frames;
        SELECT_VIEW_FRAMES(sprite_arg, anim_table, actor->creature.facing);
        return;
    }
    sprite = sprite_arg;
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == garuda_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, garuda_reset_direction_frames) != 0) {
            return;
        }
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        {
            void *current_anim;
            u8 *anim_table;
            switch (body->action_id) {
            case ACTOR_STATE_NO_OP:
                break;

            default:
                body->action_id = ACTOR_STATE_NO_OP;
                break;

            }

            current_anim = sprite->frameTable;
            anim_table = garuda_walk_direction_frames;
            if (current_anim != anim_table) {
                SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
                sprite->frame_ticks = 1;
                body->action_data.halves.high = 0;
                body->tail.scratch.garuda.bob_phase = 0;
            }
        }
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, garuda_hp_delta_direction_frames) != 0) {
                return;
            }
        }
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            s16 adjusted_offset;
            begin_carried_actor_state(body, position, sprite, actor);
            adjusted_offset = body->height_offset.parts.high - body->action_data.halves.high;
            body->action_data.halves.high = 0;
            body->tail.scratch.garuda.bob_phase = 0;
            body->height_offset.parts.high = adjusted_offset;
            func_80173834(body, position, sprite, actor);
            return;
        }
        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(body, position, sprite, actor);
        }
    }
    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;
    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_monster_move(body, position, sprite, actor);
            return;
        }
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_monster_turn_choice(body, position, sprite, 0) == 0) {
                return;
            }
            action = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->creature.action_flags = action;
            if (!(action & ACTOR_ACTION_PENDING)) {
                choose_monster_move(body, position, sprite, actor);
                return;
            }
        }
        action = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
        if (((u32) (action - 1)) >= TURN_ACTION_WAIT) {
            choose_monster_move(body, position, sprite, actor);
            return;
        }
        switch (action) {
        case TURN_ACTION_SPECIAL:
        {
            ActorRecord *target = probe_directional_neighbor(actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
            body->tail.scratch.garuda.target = target;
            if (target == 0) {
                choose_monster_move(body, position, sprite, actor);
                return;
            }
            if (is_actor_abduct_proof(target) != 0) {
                choose_monster_move(body, position, sprite, actor);
                return;
            }
            if (body->tail.scratch.garuda.target->creature.species < MONSTER_WALL_OF_FIRE) {
                begin_garuda_abduct(body, position, sprite, actor);
                return;
            }
            choose_monster_move(body, position, sprite, actor);
            return;
        }
        case TURN_ACTION_ATTACK:
            if (try_monster_attack(body, position, sprite, actor) != 0) {
                return;
            }
            begin_monster_attack_without_gravity(body, position, sprite, actor);
            return;
        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
        {
            SpriteFrameState *player_pos = &reference_tile_object;
            ActorRecord *player;
            s16 facing_angle;
            facing_angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                player_pos->tile_x, player_pos->tile_y, &direction_aux);
            player = primary_actor_record;
            actor->creature.facing = facing_angle;
            if (player->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(body, position, sprite, garuda_spell_direction_frames, dispatch_garuda_actions);
                return;
            }
        }
        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(body, position, sprite, garuda_spell_direction_frames, dispatch_garuda_actions);
            return;
        case TURN_ACTION_UNUSED:
        case TURN_ACTION_SPECIAL_2:
        case TURN_ACTION_MOVE:
        default:
            choose_monster_move(body, position, sprite, actor);
            return;
        }
    }
    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;
        if ((room_index < 0) || (!(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM))) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                SpriteFrameState *player_pos = &reference_tile_object;
                if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
                    player_pos->tile_x, player_pos->tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, player_pos->tile_x,
                        player_pos->tile_y, &direction_aux);
                }
            }
        }
    }

}
