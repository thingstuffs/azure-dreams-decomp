#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/u_boat_frames.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/effect/shade.h"



#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/monster/u_boat.h"





#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/dragon/transition_effect.h"

/* Handle U-Boat's turn and status changes. Surface before attacking, casting or resting at zero MP. The two special
 * commands scout or dive when surfaced and bring U-Boat up when submerged. */
void update_actor_turn_and_action(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    enum { U_BOAT_SURFACE_FOR_ABILITY = 1 };
    u16 facing_flags;
    s8 room_id;
    ActorRecord *player_actor;

    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        entity->action_id = ACTOR_STATE_NO_OP;
        advance_u_boat_turn_path(entity, position, sprite, actor);
        return;
    }

    if (actor->creature.mp == 0) {
        if (entity->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
            begin_actor_out_of_mp(entity, position, sprite, actor);
            if (sprite->frameTable == uboat_sleep_direction_frames) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, uboat_reset_direction_frames, actor->creature.facing);
            return;
        } else {
            begin_u_boat_surface(entity, position, sprite, 0, U_BOAT_SURFACE_ONLY);
            return;
        }
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == uboat_sleep_direction_frames) {
            entity->action_id = ACTOR_STATE_ASLEEP;
            entity->action_phase = ACTOR_REST_WAIT;
            entity->action_callback.handler = 0;
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(entity, position, sprite, uboat_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(entity, position, sprite, actor);
            return;
        }

        if (entity->action_id != ACTOR_STATE_NO_OP) {
            entity->action_id = ACTOR_STATE_NO_OP;
        }
        if (entity->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
            if (sprite->frameTable != uboat_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, uboat_direction_frames, actor->creature.facing);
                sprite->frame_ticks = 1;
                entity->action_count = 0;
                entity->action_work.parts.high = 0;
                if (entity->tail.scratch.u_boat.state == 0) {
                    create_owner_linked_directional_object(entity, position, sprite);
                }
            } else if (entity->tail.scratch.u_boat.state == 0) {
                create_owner_linked_directional_object(entity, position, sprite);
            }
            if (entity->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
                actor->creature.state_flags |= ACTOR_HOVERING;
                entity->action_state_flags &= ~ACTION_NO_GRAVITY;
            }
        }

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(entity, position, sprite, uboat_hurt_direction_frames) != 0) {
                return;
            }
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            s16 height_delta;

            begin_carried_actor_state(entity, position, sprite, actor);
            height_delta = entity->height_offset.parts.high - entity->action_work.parts.high;
            entity->action_work.parts.high = 0;
            entity->action_count = 0;
            entity->height_offset.parts.high = height_delta;
            update_u_boat_parent_motion(entity, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            apply_pending_actor_level_up(entity, position, sprite, actor);
        }
    }

    room_id = find_active_room_at_tile(sprite->tile_x,
        sprite->tile_y);
    sprite->room_index = room_id;

    if (actor->creature.pending_turn_updates > 0) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_and_execute_actor_step(entity, position, sprite, actor);
            return;
        }
        if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                if (move_actor_after_in_turn_order(actor,
                        NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                    return;
                }
            }
            if (resolve_monster_turn_choice(entity, position, sprite, 0) == 0) {
                return;
            }
            actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            if (!(actor->creature.action_flags & ACTOR_ACTION_PENDING)) {
                choose_and_execute_actor_step(entity, position, sprite, actor);
                return;
            }
        }

        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_ATTACK:
            if (try_u_boat_attack_or_surface(entity, position, sprite, actor) != MONSTER_ATTACK_REJECTED) {
                return;
            }
            begin_u_boat_attack_action(entity, position, sprite, actor);
            return;

        case TURN_ACTION_SPECIAL:
            if (entity->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
                begin_u_boat_scouting(entity, position, sprite, actor);
                return;
            }
            begin_u_boat_surface(entity, position, sprite, 1, U_BOAT_SURFACE_ONLY);
            return;

        case TURN_ACTION_SPECIAL_2:
            if (entity->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
                begin_u_boat_submerge(entity, position, sprite, actor);
                return;
            }
            begin_u_boat_surface(entity, position, sprite, 1, U_BOAT_SURFACE_ONLY);
            return;

        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            if (entity->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
                ActorRecord *player;
                s16 facing;

                facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &facing_flags);
                player = primary_actor_record;
                actor->creature.facing = facing;
                if (player->action_id != ACTOR_STATE_ATTACK) {
                    update_actor_status_and_mp(actor);
                    return;
                }
                if (entity->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
                    begin_u_boat_spell_or_join_attack(entity, position, sprite, u_boat_spell_direction_frames, update_actor_turn_and_action);
                    return;
                }
            }
            player_actor = &dungeon_player_actor->actor;

            if ((unsigned short)player_actor->action_data.halves.high != 0) {
                choose_and_execute_actor_step(entity, position, sprite, actor);
                return;
            }
            player_actor->action_data.halves.high = 2;
            begin_u_boat_surface(entity, position, sprite, 1, U_BOAT_SURFACE_FOR_COMBINED);
            return;

        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_3:
            if (entity->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) {
                begin_actor_spell_action(entity, position, sprite, u_boat_spell_direction_frames, update_actor_turn_and_action);
                return;
            }
            begin_u_boat_surface(entity, position, sprite, 1, U_BOAT_SURFACE_FOR_ABILITY);
            return;

        case TURN_ACTION_MOVE:
        default:
            choose_and_execute_actor_step(entity, position, sprite, actor);
            return;
        }
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        if ((room_id < 0) ||
            !(dungeon_rooms[room_id].flags & ROOM_HOLY_BEAM)) {
            if (!(actor->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->creature.facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &facing_flags);
                }
            }
        }
    }
}
