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
#include "records/Rec_func_800A9E70_arg0.h"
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

/* Updates dungeon actor animation, status, and action dispatch. */
void update_actor_turn_and_action(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    u16 distance;
    s8 room_id;
    u16 action_state;
    ActorRecord *leader;

    if (g_dungeon_status.flags & 0x1000) {
        entity->action_id = ACTOR_STATE_NO_OP;
        advance_aura_actor_turn_path(entity, position, sprite, actor);
        return;
    }

    if (actor->mp == 0) {
        if (entity->tail.scratch.u_boat.aura_active == 0) {
            u8 *anim_table;

            advance_actor_pending_action(entity, position, sprite, actor);
            if (sprite->frameTable == uboat_action_frames) {
                return;
            }
            anim_table = u_boat_frame_set;
            sprite->frameTable = anim_table;
            select_sprite_entry(sprite,
                anim_table[VIEW_DIRECTION(actor->facing)],
                0);
            return;
        } else {
            begin_actor_exclusive_action(entity, position, sprite, 0, 0);
            return;
        }
    }

    if (actor->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == uboat_action_frames) {
            entity->action_id = ACTOR_STATE_ASLEEP;
            entity->action_phase = ACTOR_REST_WAIT;
            entity->action_callback.handler = 0;
            actor->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(entity, position, sprite, u_boat_frame_set) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & 0x2000)) {
        if (actor->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(entity, position, sprite, actor);
            return;
        }

        if (entity->action_id != ACTOR_STATE_NO_OP) {
            entity->action_id = ACTOR_STATE_NO_OP;
        }
        if (entity->tail.scratch.u_boat.aura_active == 0) {
            u8 *anim_table = uboat_default_frames;
            u8 is_active;

            if (sprite->frameTable != anim_table) {
                sprite->frameTable = anim_table;
                select_sprite_entry(sprite,
                    anim_table[VIEW_DIRECTION(actor->facing)],
                    0);
                sprite->frame_ticks = 1;
                is_active = entity->tail.scratch.u_boat.state;
                entity->action_count = 0;
                entity->action_work.parts.high = 0;
            } else {
                is_active = entity->tail.scratch.u_boat.state;
            }
            if (is_active == 0) {
                create_owner_linked_directional_object(entity, position, sprite);
            }
            if (entity->tail.scratch.u_boat.aura_active == 0) {
                actor->flags1C |= ACTOR_HOVERING;
                entity->action_state_flags &= 0xFFF7;
            }
        }

        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(entity, position, sprite, uboat_ready_frames) != 0) {
                return;
            }
        }

        if (actor->flags1C & ACTOR_LIFTED) {
            s16 height_delta;

            begin_actor_move_to_target_facing(entity, position, sprite, actor);
            height_delta = entity->height_offset.parts.high - entity->action_work.parts.high;
            entity->action_work.parts.high = 0;
            entity->action_count = 0;
            entity->height_offset.parts.high = height_delta;
            update_actor_action_transition(entity, position, sprite, actor);
            return;
        }

        if (can_entity_gain_level(actor) != 0) {
            process_selected_actor_record(entity, position, sprite, actor);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x,
        sprite->tile_y);
    sprite->room_index = room_id;

    if (actor->pending_turn_updates > 0) {
        if (actor->flags1C & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
            choose_and_execute_actor_step(entity, position, sprite, actor);
            return;
        }
        if (!(actor->action_flags & ACTOR_ACTION_PENDING)) {
            if (g_dungeon_status.flags & 0x2000) {

                if (check_entity_relation(actor,
                        NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                    return;
                }
            }
            if (relink_hikewne_path(entity, position, sprite, 0) == 0) {
                return;
            }
            action_state = actor->action_flags | ACTOR_ACTION_AUTOMATIC;
            actor->action_flags = action_state;
            if (!(action_state & ACTOR_ACTION_PENDING)) {
                choose_and_execute_actor_step(entity, position, sprite, actor);
                return;
            }
        }

        action_state = actor->action_flags & ACTOR_ACTION_CODE_MASK;
        switch (action_state) {
        case TURN_ACTION_ATTACK:
            if ((s16)try_turn_actor_toward_target(entity, position, sprite, actor) != 0) {
                return;
            }
            begin_u_boat_attack_action(entity, position, sprite, actor);
            return;

        case TURN_ACTION_SPECIAL:
            if (entity->tail.scratch.u_boat.aura_active == 0) {
                complete_actor_action(entity, position, sprite, actor);
                return;
            }
            begin_actor_exclusive_action(entity, position, sprite, 1, 0);
            return;

        case TURN_ACTION_SPECIAL_2:
            if (entity->tail.scratch.u_boat.aura_active == 0) {
                finish_actor_effect_action(entity, position, sprite, actor);
                return;
            }
            begin_actor_exclusive_action(entity, position, sprite, 1, 0);
            return;

        case TURN_ACTION_WAIT:
            update_actor_status_and_mp(actor);
            return;

        case TURN_ACTION_COMBINED_1:
        case TURN_ACTION_COMBINED_2:
        case TURN_ACTION_COMBINED_3:
            if (entity->tail.scratch.u_boat.aura_active == 0) {
                ActorRecord *player;
                s16 facing;

                facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y,
                    &distance);
                player = primary_actor_record;
                actor->facing = facing;
                if (player->action_id != ACTOR_STATE_ATTACK) {
                    update_actor_status_and_mp(actor);
                    return;
                }
                if (entity->tail.scratch.u_boat.aura_active == 0) {
                    prepare_actor_directional_action(entity, position, sprite, u_boat_spell_direction_frames, update_actor_turn_and_action);
                    return;
                }
            }
            leader = dungeon_actor_ring_anchor;

            if ((unsigned short)leader->action_data.halves.high != 0) {
                choose_and_execute_actor_step(entity, position, sprite, actor);
                return;
            }
            leader->action_data.halves.high = 2;
            begin_actor_exclusive_action(entity, position, sprite, 1, 2);
            return;

        case TURN_ACTION_ABILITY_2:
        case TURN_ACTION_ABILITY_1:
        case TURN_ACTION_ABILITY_3:
            if (entity->tail.scratch.u_boat.aura_active == 0) {
                begin_actor_spell_action(entity, position, sprite, u_boat_spell_direction_frames, update_actor_turn_and_action);
                return;
            } else {
                s32 action_mode = 1;

                begin_actor_exclusive_action(entity, position, sprite,
                    1, action_mode);
                return;
            }

        case TURN_ACTION_MOVE:
        default:
            choose_and_execute_actor_step(entity, position, sprite, actor);
            return;
        }
    }

    if (!(actor->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) ||
            !(dungeon_rooms[room_index].flags & 2)) {
            if (!(actor->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    actor->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                }
            }
        }
    }
}
