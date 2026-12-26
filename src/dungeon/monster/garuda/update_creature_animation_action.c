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
void update_creature_animation_action(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite_arg, ActorRecord *creature) {
    u16 direction_aux;
    s8 room_id;
    u16 action;
    SpriteFrameState *sprite;
    u32 dungeon_flags = g_dungeon_status.flags;
    if (dungeon_flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_stored_entity_path(actor, position, sprite_arg, creature);
        return;
    }
    if (creature->mp == 0) {
        u8 *anim_table;
        advance_actor_pending_action(actor, position, sprite_arg, creature);
        if (sprite_arg->frameTable == garuda_frame_set_2) {
            return;
        }
        anim_table = garuda_zero_mp_direction_frames;
        SELECT_VIEW_FRAMES(sprite_arg, anim_table, creature->facing);
        return;
    }
    sprite = sprite_arg;
    if (creature->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == garuda_frame_set_2) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            creature->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(actor, position, sprite, garuda_zero_mp_direction_frames) != 0) {
            return;
        }
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (creature->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, creature);
            return;
        }
        {
            void *current_anim;
            u8 *anim_table;
            switch (actor->action_id) {
            case ACTOR_STATE_NO_OP:
                break;

            default:
                actor->action_id = ACTOR_STATE_NO_OP;
                break;

            }

            current_anim = sprite->frameTable;
            anim_table = garuda_walk_direction_frames;
            if (current_anim != anim_table) {
                SELECT_VIEW_FRAMES(sprite, anim_table, creature->facing);
                sprite->frame_ticks = 1;
                actor->action_data.halves.high = 0;
                actor->tail.scratch.garuda.bob_phase = 0;
            }
        }
        creature->flags1C |= ACTOR_HOVERING;
        actor->action_state_flags &= ~ACTION_NO_GRAVITY;
        if (creature->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, position, sprite, garuda_hp_delta_direction_frames) != 0) {
                return;
            }
        }
        if (creature->flags1C & ACTOR_LIFTED) {
            s16 adjusted_offset;
            begin_actor_move_to_target_facing(actor, position, sprite, creature);
            adjusted_offset = actor->height_offset.parts.high - actor->action_data.halves.high;
            actor->action_data.halves.high = 0;
            actor->tail.scratch.garuda.bob_phase = 0;
            actor->height_offset.parts.high = adjusted_offset;
            func_80173834(actor, position, sprite, creature);
            return;
        }
        if (can_entity_gain_level(creature) != 0) {
            process_selected_actor_record(actor, position, sprite, creature);
        }
    }
    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;
    if (creature->pending_turn_updates > 0) {
        if (creature->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(creature);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_monster_move(actor, position, sprite, creature);
            return;
        }
        if (!(creature->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                if (check_entity_relation(creature, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_monster_turn_choice(actor, position, sprite, 0) == 0) {
                return;
            }
            action = creature->action_flags | ACTOR_ACTION_AUTOMATIC;
            creature->action_flags = action;
            if (!(action & ACTOR_ACTION_PENDING)) {
                choose_monster_move(actor, position, sprite, creature);
                return;
            }
        }
        action = creature->action_flags & ACTOR_ACTION_CODE_MASK;
        if (((u32) (action - 1)) >= TURN_ACTION_WAIT) {
            choose_monster_move(actor, position, sprite, creature);
            return;
        }
        switch (action) {
        case TURN_ACTION_SPECIAL:
        {
            ActorRecord *target = probe_directional_neighbor(creature, sprite->tile_x, sprite->tile_y, creature->facing);
            actor->tail.scratch.garuda.target = target;
            if (target == 0) {
                choose_monster_move(actor, position, sprite, creature);
                return;
            }
            if (is_actor_abduct_proof(target) != 0) {
                choose_monster_move(actor, position, sprite, creature);
                return;
            }
            if (actor->tail.scratch.garuda.target->species < MONSTER_WALL_OF_FIRE) {
                begin_garuda_abduct(actor, position, sprite, creature);
                return;
            }
            choose_monster_move(actor, position, sprite, creature);
            return;
        }
        case TURN_ACTION_ATTACK:
            if (try_monster_attack(actor, position, sprite, creature) != 0) {
                return;
            }
            begin_monster_attack_without_gravity(actor, position, sprite, creature);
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
            creature->facing = facing_angle;
            if (player->action_id == ACTOR_STATE_ATTACK) {
                begin_actor_spell_action(actor, position, sprite, garuda_frame_set, update_creature_animation_action);
                return;
            }
        }
        /* fallthrough */
        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(creature);
            return;
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_3:
            begin_actor_spell_action(actor, position, sprite, garuda_frame_set, update_creature_animation_action);
            return;
        case TURN_ACTION_UNUSED:
        case TURN_ACTION_SPECIAL_2:
        case TURN_ACTION_MOVE:
        default:
            choose_monster_move(actor, position, sprite, creature);
            return;
        }
    }
    if (!(creature->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;
        if ((room_index < 0) || (!(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM))) {
            if (!(creature->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {
                SpriteFrameState *player_pos = &reference_tile_object;
                if (test_neighbor_position_relation(sprite->tile_x, sprite->tile_y,
                    player_pos->tile_x, player_pos->tile_y) != 0) {
                    creature->facing = get_rounded_facing_and_rounding_flag(sprite->tile_x,
                        sprite->tile_y, player_pos->tile_x,
                        player_pos->tile_y, &direction_aux);
                }
            }
        }
    }

}
