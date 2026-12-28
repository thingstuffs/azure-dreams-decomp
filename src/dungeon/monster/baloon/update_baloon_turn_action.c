#include "dungeon/monster/kewne.h"
#include "dungeon/monster/baloon_frames.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/baloon.h"
#include "common.h"
#include "dungeon/level/scripted_boundary.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"
#include "dungeon.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/troll.h"
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"

/* Update actor movement, animation, and action handling for the dungeon turn. */
void update_baloon_turn_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 direction_flags;
    s8 room_id;
    u16 action_state;
    u32 initial_flags = g_dungeon_status.flags;

    if (initial_flags & TURN_ACTORS_MOVE) {
        body->action_id = ACTOR_STATE_NO_OP;
        advance_baloon_along_path(body, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        u8 *anim_table;

        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable == baloon_sleep_direction_frames) {
            return;
        }
        anim_table = baloon_reset_direction_frames;
        SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == baloon_sleep_direction_frames) {
            body->action_id = ACTOR_STATE_ASLEEP;
            body->action_phase = ACTOR_REST_WAIT;
            body->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, baloon_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        u8 current_state;
        u32 idle_state;
        void *current_anim;
        u8 *anim_table;

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        current_state = body->action_id;
        idle_state = ACTOR_STATE_NO_OP;

        if (current_state != idle_state) {
            body->action_id = idle_state;
        }
        current_anim = sprite->frameTable;
        anim_table = baloon_default_frames;
        if (current_anim != anim_table) {
            SELECT_VIEW_FRAMES(sprite, anim_table, actor->creature.facing);
            sprite->frame_ticks = 1;
            body->action_work.parts.high = 0;
            body->action_count = 0;
        }

        actor->creature.state_flags |= ACTOR_HOVERING;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, baloon_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            s16 base_height;

            begin_carried_actor_state(body, position, sprite, actor);
            base_height = body->height_offset.parts.high - body->action_work.parts.high;
            body->action_work.parts.high = 0;
            body->action_count = 0;
            body->height_offset.parts.high = base_height;
            func_8017531C(body, position, sprite, actor);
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
        if ((sprite->tile_x != reference_tile_object.tile_x || sprite->tile_y != reference_tile_object.tile_y)) {
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
                    ObjectNodeHeader *previous_node;
                    ActorRecord *previous_actor;

                    previous_node = primary_actor_record->creature.previous_actor_header;
                    previous_actor = NODE_BODY(previous_node);
                    if (move_actor_after_in_turn_order(actor,
                            previous_actor) != 0) {
                        return;
                    }
                }
                if (resolve_monster_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                action_state = actor->creature.action_flags | ACTOR_ACTION_AUTOMATIC;
                actor->creature.action_flags = action_state;
                if (!(action_state & ACTOR_ACTION_PENDING)) {
                    choose_baloon_move(body, position, sprite, actor);
                    return;
                }
            }

            action_state = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_state) {
            case TURN_ACTION_ATTACK:
                if (try_baloon_attack(body, position, sprite, actor) != 0) {
                    return;
                }
                begin_baloon_attack(body, position, sprite, actor);
                return;

            case TURN_ACTION_SPECIAL_2:
                if (scripted_boundary_active != 0) {
                    update_actor_status_and_mp(actor);
                    return;
                }
                begin_baloon_teleport(body, position, sprite, actor);
                return;

            case TURN_ACTION_SPECIAL:
                if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
                    update_actor_status_and_mp(actor);
                    return;
                }
                begin_baloon_carry_up(body, position, sprite, actor);
                return;

            case TURN_ACTION_COMBINED_1:
            case TURN_ACTION_COMBINED_2:
            case TURN_ACTION_COMBINED_3:
            {
                ActorRecord *player;
                s16 heading;

                heading = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &direction_flags);
                player = primary_actor_record;
                actor->creature.facing = heading;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(body, position, sprite, baloon_attack_frames, update_baloon_turn_action);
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
                begin_actor_spell_action(body, position, sprite, baloon_attack_frames, update_baloon_turn_action);
                return;

            case TURN_ACTION_UNUSED:
            case TURN_ACTION_MOVE:
            default:
                break;
            }
        }
        choose_baloon_move(body, position, sprite, actor);
        return;
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) || !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &direction_flags);
                }
            }
        }
    }
}
