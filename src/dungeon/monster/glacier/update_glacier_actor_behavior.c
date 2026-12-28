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
    SVECTOR spawn_offset;
    u32 initial_flags = g_dungeon_status.flags;

    actor = body;
    context = position;
    sprite = sprite_arg;
    stats = stats_arg;

    if (initial_flags & TURN_ACTORS_MOVE) {
        actor->action_id = ACTOR_STATE_NO_OP;
        begin_monster_path_step_or_hop(actor, context, sprite, stats);
        return;
    }

    if (stats->creature.mp == 0) {
        begin_actor_out_of_mp(actor, context, sprite, stats);
        if (sprite->frameTable != glacier_sleep_direction_frames) {
            u8 *state_table = glacier_reset_direction_frames;

            SELECT_VIEW_FRAMES(sprite, state_table, stats->creature.facing);
            return;
        }
        return;
    }

    if (stats->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == glacier_sleep_direction_frames) {
            actor->action_id = ACTOR_STATE_ASLEEP;
            actor->action_phase = ACTOR_REST_WAIT;
            actor->action_callback.handler = 0;
            stats->creature.state_flags &= ~ACTOR_HOVERING;
            return;
        }
        if (try_begin_actor_sleep(actor, context, sprite, glacier_reset_direction_frames)) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (stats->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, context, sprite, stats);
            return;
        }

        if (actor->action_id != ACTOR_STATE_NO_OP) {
            u8 *state_table = glacier_direction_frames;

            if (sprite->frameTable != state_table) {
                SELECT_VIEW_FRAMES(sprite, state_table, stats->creature.facing);
            }
            actor->action_count = 0;
            actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
            actor->action_id = ACTOR_STATE_NO_OP;
        }

        actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        if (stats->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(actor, context, sprite, glacier_hurt_direction_frames)) {
                return;
            }
        }

        if (stats->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor, context, sprite, stats);
            func_8017412C(actor, context, sprite, stats);
            return;
        }

        if (can_entity_gain_level(stats) != 0) {
            apply_pending_actor_level_up(actor, context, sprite, stats);
        }
    }

    room_id = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
    sprite->room_index = room_id;

    if (stats->creature.pending_turn_updates > 0) {
        if (!(stats->creature.state_flags & ACTOR_PARALYZED)) {
            if ((sprite->tile_x == reference_tile_object.tile_x && sprite->tile_y == reference_tile_object.tile_y)) {
                choose_monster_move(actor, context, sprite, stats);
                return;
            }
            if (!(stats->creature.action_flags & ACTOR_ACTION_PENDING)) {
                if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {

                    if (move_actor_after_in_turn_order(stats,
                            NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                        return;
                    }
                }
                if (resolve_monster_turn_choice(actor, context, sprite, 0) == 0) {
                    return;
                }
                stats->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
                if (!(stats->creature.action_flags & ACTOR_ACTION_PENDING)) {
                    choose_monster_move(actor, context, sprite, stats);
                    return;
                }
            }

            switch (stats->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ATTACK:
                if (try_monster_attack(actor, context, sprite, stats) == 0) {
                    begin_monster_attack(actor, context, sprite, stats);
                    return;
                }
                return;

            case TURN_ACTION_SPECIAL:
                begin_monster_special_action(actor, context, sprite, stats);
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
                stats->creature.facing = heading;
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
        choose_monster_move(actor, context, sprite, stats);
        return;
    } else if (!(stats->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        s32 room_index = room_id;

        if ((room_index < 0) || !(dungeon_rooms[room_index].flags & ROOM_HOLY_BEAM)) {
            if (!(stats->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED))) {

                if (are_tiles_adjacent_no_cross_room_diagonal(
                        sprite->tile_x, sprite->tile_y,
                        reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
                    stats->creature.facing = get_rounded_facing_and_rounding_flag(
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
    if (stats->creature.state_flags & ACTOR_PARALYZED) {
        return;
    }

    main_table = glacier_direction_frames;

    if (sprite->frameTable != main_table) {
        if (sprite->frameTable != glacier_frame_set_1) {
            SELECT_VIEW_FRAMES(sprite, main_table, stats->creature.facing);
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

            SELECT_VIEW_FRAMES(sprite, alt_table, stats->creature.facing);
            advance_sprite_animation_and_textures(sprite);

            /* BYTES: without the loop that runs once, two of the values end up in swapped registers and do not match. */
            do {
                object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            } while (0);
            if (object != 0) {
                SpriteFrameState *owner;
                SpriteFrameState *object_sprite;

                initialize_depth_sprite_object(object, actor, context);
                object->update_callback = apply_relative_projected_depth;
                object_data = NODE_BODY(object);
                object_data->reference_position = context;
                object_data->facing = stats->creature.facing;

                owner = NODE_HEADER(actor)->sprite;

                if (get_sprite_attachment_offset(
                        owner->source, owner, &spawn_offset, 0xF)) {
                    ObjectPosition *object_position = object->position;

                    object_position->x.w.i += spawn_offset.vx;
                    object_position->y.w.i += spawn_offset.vy;
                    object_position->z.w.i += spawn_offset.vz;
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

        SELECT_VIEW_FRAMES(sprite, state_table, stats->creature.facing);
        actor->action_count = 0;
        actor->action_work.parts.ticks = (rand() & 0x1F) + 0xF;
    }
}
