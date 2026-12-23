#include "dungeon/monster/kewne.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "common.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/glacier/projected_depth.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "slus.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "sdk/libc.h"




#include "dungeon/monster/dragon/transition_effect.h"
#include "dungeon/monster/grineut/path_motion.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/monster/glacier/direction_frames.h"

#include "dungeon/monster/glacier.h"

#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/modules.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/glacier_frames.h"
#include "dungeon/monster/saber.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"




/* Updates actor behavior, facing, and timed animation effects in the dungeon. */
/* Dispatches Glacier's movement, attacks, spells, and turn processing, adding timed idle gestures and an
 * attached effect. */
void update_glacier_actor_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite_arg, ActorRecord *stats_arg) {
    u8 *main_table;
    ActorRecord *actor;
    ObjectPosition *context;
    SpriteFrameState *sprite;
    ActorRecord *stats;
    s8 room_id;
    u16 distance;
    GteOffset spawn_offset;
    u32 initial_flags = g_dungeon_status.flags;

    actor = body;
    context = position;
    sprite = sprite_arg;
    stats = stats_arg;

    if (initial_flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        advance_grineut_stored_path(actor, context, sprite, stats);
        return;
    }

    if (stats->mp == 0) {
        advance_actor_pending_action(actor, context, sprite, stats);
        if (sprite->frameTable != glacier_frame_set_2) {
            u8 *state_table = glacier_zero_mp_direction_frames;

            sprite->frameTable = state_table;
            select_sprite_entry(sprite,
                state_table[VIEW_DIRECTION(stats->facing)],
                0);
            return;
        }
        return;
    }

    if (stats->flags1C & ACTOR_ASLEEP) {
        if (sprite->frameTable == glacier_frame_set_2) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            stats->flags1C &= ~ACTOR_HOVERING;
            return;
        }
        if (reset_actor_action_state(actor, context, sprite, glacier_zero_mp_direction_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (stats->flags1C & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, context, sprite, stats);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {
            u8 *state_table = glacier_direction_frames;

            if (sprite->frameTable != state_table) {
                sprite->frameTable = state_table;
                select_sprite_entry(sprite,
                    state_table[VIEW_DIRECTION(stats->facing)],
                    0);
            }
            actor->action_count = 0;
            actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
            actor->action_id = ACTOR_STATE_NO_OP;
        }

        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (stats->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor, context, sprite, glacier_ready_action_frames)) {
                return;
            }
        }

        if (stats->flags1C & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(actor, context, sprite, stats);
            func_8017412C(actor, context, sprite, stats);
            return;
        }

        if (can_entity_gain_level(stats) != 0) {
            process_selected_actor_record(actor, context, sprite, stats);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (stats->pending_turn_updates > 0) {
        if (!(stats->flags1C & ACTOR_PARALYZED)) {
            if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
                choose_block_move_slot_a(actor, context, sprite, stats);
                return;
            }
            if (!(stats->action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                    if (check_entity_relation(stats,
                            NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (relink_hikewne_path(actor, context, sprite, 0) == 0) {
                    return;
                }
                stats->action_flags |= ACTOR_ACTION_AUTOMATIC;
                if (!(stats->action_flags & ACTOR_ACTION_PENDING)) {
                    choose_block_move_slot_a(actor, context, sprite, stats);
                    return;
                }
            }

            switch (stats->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ATTACK:
                if (try_dragon_attack(actor, context, sprite, stats) == 0) {
                    begin_dragon_attack(actor, context, sprite, stats);
                    return;
                }
                return;

            case TURN_ACTION_SPECIAL:
                begin_saber_break_obstacles(actor, context, sprite, stats);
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
                    &distance);
                player = primary_actor_record;
                stats->facing = heading;
                if (player->action_id == ACTOR_STATE_ATTACK) {
                    begin_actor_spell_action(actor, context, sprite, glacier_spell_direction_frames, update_glacier_actor_behavior);
                    return;
                }
                break;
            }
            case TURN_ACTION_ABILITY_1:
            case TURN_ACTION_ABILITY_2:
            case TURN_ACTION_ABILITY_3:
                goto aaf_cleanup;
            case TURN_ACTION_WAIT:
                break;
            default:
                goto ordinary_cleanup;
            }
        }
special_cleanup:
        update_actor_status_and_mp(stats);
        return;

aaf_cleanup:
        begin_actor_spell_action(actor, context, sprite, glacier_spell_direction_frames, update_glacier_actor_behavior);
        return;

ordinary_cleanup:
        choose_block_move_slot_a(actor, context, sprite, stats);
        return;
    } else if (!(stats->flags1C & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) || !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(stats->flags1C & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (test_neighbor_position_relation(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    stats->facing = get_rounded_facing_and_rounding_flag(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y,
                        &distance);
                }
            }
        }
    }

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        return;
    }
    if (sprite->flags & SPRITE_UPDATED_THIS_FRAME) {
        return;
    }
    if (stats->flags1C & ACTOR_PARALYZED) {
        return;
    }

    main_table = glacier_direction_frames;

    if (sprite->frameTable != main_table) {
        if (sprite->frameTable != glacier_frame_set_1) {
            sprite->frameTable = main_table;
            select_sprite_entry(sprite,
                main_table[VIEW_DIRECTION(stats->facing)],
                0);
            actor->action_count = 0;
            actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
        }
    }

    if (sprite->frameTable == main_table) {
        s16 idle_timer = actor->action_count++;
        if (idle_timer >= actor->action_work.parts.ticks) {
            ObjectNodeHeader *object;
            GlacierProjectedDepthBody *object_data;

            u8 *alt_table = glacier_frame_set_1;

            sprite->frameTable = alt_table;
            select_sprite_entry(sprite,
                alt_table[VIEW_DIRECTION(stats->facing)],
                0);
            advance_sprite_animation_and_textures(sprite);

            /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
            do {
                object = allocate_flagged_object_node(0x212);
            } while (0);
            if (object != 0) {
                SpriteFrameState *owner;
                SpriteFrameState *object_sprite;

                initialize_depth_sprite_object(object, actor, context);
                object->update_callback = apply_relative_projected_depth;
                object_data = NODE_BODY(object);
                object_data->reference_position = context;
                object_data->facing = stats->facing;

                owner = NODE_HEADER(actor)->sprite;

                if (resolve_record_orientation_or_fallback(
                        owner->source, owner, &spawn_offset.orientation, 0xF)) {
                    ObjectPosition *object_position = object->position;

                    object_position->x.w.i += spawn_offset.distance[0];
                    object_position->y.w.i += spawn_offset.distance[1];
                    object_position->z.w.i += spawn_offset.distance[2];
                }
                object_sprite = object->sprite;
                object_sprite->flags |= SPRITE_HIDDEN;
                select_record_entry_and_value(object_sprite, &secondary_sprite, 0);
            }
        }
    }

    if (sprite->frameTable == glacier_frame_set_1 &&
        (sprite->flags & SPRITE_ANIM_DONE)) {
        u8 *state_table = glacier_direction_frames;

        sprite->frameTable = state_table;
        select_sprite_entry(sprite,
            state_table[VIEW_DIRECTION(stats->facing)],
            0);
        actor->action_count = 0;
        actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
    }
}
