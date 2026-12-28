#include "shared/sprite_frame_state.h"
#include "dungeon/monster/action_entries.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/kraken.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/kraken_frames.h"

#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/kewne.h"


#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

/* Updates the actor animation and dispatches dungeon actions based on status and position. */
/* Selects Kraken's movement, attacks, spells, and turn processing, resetting its vertical animation state
 * on return to idle. */
void update_actor_animation_and_dispatch(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 direction_aux;
    ActorActionHandler next_handler;
    s32 status_flags;
    s32 action_id;
    s8 room_id;
    s16 angle;
    ActorRecord *active_actor;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_actor_path_and_facing(body, position, sprite, actor);
        return;
    }
    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == &kraken_sleep_direction_frames) {
            return;
        }
        sprite->frameTable = kraken_frame_set_6;
        select_sprite_entry(sprite, *(kraken_frame_set_6 + VIEW_DIRECTION(actor->creature.facing)), 0);
        return;
    }
    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == &kraken_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, &kraken_frame_set_6) != 0) {
            return;
        }
    }
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
        }
        if (sprite->frameTable != &kraken_direction_frames) {
            sprite->frameTable = kraken_direction_frames;
            select_sprite_entry(sprite, *(kraken_direction_frames + VIEW_DIRECTION(actor->creature.facing)), 0);
            sprite->frame_ticks = 1;
            body->tail.scratch.kraken.height_offset.halves.high = 0;
            body->tail.scratch.kraken.unk_A8 = 0;
        }
        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, kraken_hurt_direction_frames) != 0) {
                return;
            }
        }
        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->tail.scratch.kraken.unk_A8 = 0;
            func_80173D10(body, position, sprite, actor);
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
        if (sprite->tile_x != reference_tile_object.tile_x || sprite->tile_y != reference_tile_object.tile_y) {
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                    if (move_actor_after_in_turn_order(actor, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (resolve_monster_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            }
            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                action_id = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
                switch (action_id) {
                case TURN_ACTION_ATTACK:
                case TURN_ACTION_SPECIAL:
                    if (try_monster_attack(body, position, sprite, actor) != 0) {
                        return;
                    }
                    begin_monster_attack_without_gravity(body, position, sprite, actor);
                    return;
                case TURN_ACTION_COMBINED_1:
                case TURN_ACTION_COMBINED_2:
                case TURN_ACTION_COMBINED_3:
                    angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
                    active_actor = primary_actor_record;
                    actor->creature.facing = angle;
                    if (active_actor->action_id == ACTOR_STATE_ATTACK) {
                        next_handler = &update_actor_animation_and_dispatch;
                        begin_actor_spell_action(body, position, sprite, &kraken_spell_direction_frames, next_handler);
                        return;
                    }
                /* fallthrough */
                case TURN_ACTION_WAIT:
                    update_actor_status_and_mp(actor);
                    return;
                case TURN_ACTION_ABILITY_1:
                case TURN_ACTION_ABILITY_2:
                case TURN_ACTION_ABILITY_3:
                    next_handler = &update_actor_animation_and_dispatch;
                    begin_actor_spell_action(body, position, sprite, &kraken_spell_direction_frames, next_handler);
                    return;
                case TURN_ACTION_UNUSED:
                case TURN_ACTION_SPECIAL_2:
                case TURN_ACTION_MOVE:
                default:
                    break;
                }
            }
        }
        func_80171884(body, position, sprite, actor);
        return;
    }
    status_flags = actor->creature.state_flags;
    if (status_flags & ACTOR_PLAYER_SIDE) {
        return;
    }
    if (room_id >= 0) {
        if (dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM) {
            return;
        }
    }
    if (status_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) {
        return;
    }
    if (are_tiles_adjacent_no_cross_room_diagonal(sprite->tile_x, sprite->tile_y,
        reference_tile_object.tile_x, reference_tile_object.tile_y) == 0) {
        return;
    }
    angle = get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y,
        reference_tile_object.tile_x, reference_tile_object.tile_y, &direction_aux);
    actor->creature.facing = angle;
}
