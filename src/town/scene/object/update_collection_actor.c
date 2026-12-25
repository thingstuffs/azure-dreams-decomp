#include "common.h"
#include "town/scene/motion/offset_queries.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/collection.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/object/menu_visual_data.h"
#include "shared/object_node_flags.h"

/* Advances the object's motion sequence, switches animations, spawns effects, and handles its exit. */
void old_snowball_update_actor(TownCollectionActor *in0, ObjectPosition *motion, SpriteFrameState *sprite) {
    s16 *count_cursor;
    s16 next_state;
    s32 slot_count;
    s16 phase;
    s32 count_sum_or_color;
    s32 x_before_acceleration;
    s32 x_before_clamp;
    s32 velocity_component;
    s32 x_limit_flags_or_phase;
    s32 current_y;
    s32 current_x;
    s32 delta;
    s32 loop_index;
    void *animation_descriptor;
    s32 clamped_x;
    s32 tmpx;
    s32 abs_v1;
    s32 state6_v0;
    s32 state6_v1;
    s32 orbit_ticks;
    s16 approach_ticks;
    s16 high_phase_ticks;
    u16 return_ticks;
    u16 sequence_flags;
    u16 primitive_flags;
    u16 *flags;
    s32 floor_height;
    ObjectNodeHeader *spawned_object;
    CollectionScoreFollower *follower;
    TownCollectionSequence *sequence;
    SpriteFrameState *spawned_primitive;
    s32 *input;
    void (**player_callback)();

    animation_descriptor = 0;
    sequence = NULL;
    floor_height = func_8025E01C(motion);
    input = (s32 *)&devkit_game_work;
    player_callback = &devkit_player_record.action_callback;
    if (in0->state < 0xFF) {
        sequence = in0->sequence;
        if (sequence->state == 0xFF) {
            in0->state = 0xFF;
        }
        add_motion_deltas_to_position_80245C10(motion);
    } else {
        add_motion_deltas_to_position_80245C10(motion);
    }
    if (motion->z.w.i >= floor_height) {
        motion->z.w.i = floor_height;
        advance_sprite_animation_and_textures_8003EA54(sprite);
    } else {
        advance_sprite_animation_and_textures_8003EA54(sprite);
    }
    phase = in0->state;
    switch (phase) {
    case 0:
        motion->x.v = 0x03A00000;
        motion->y.v = 0x01E00000;
        motion->z.w.i = func_8025E01C(motion);
        in0->timer = 0x40;
        in0->scene.active = 0;
        in0->state = 1;
    /* fallthrough */
    case 1:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            motion->velocity_y.v = 0x80000;
            animation_descriptor = collection_actor_walk_frames;
        }
        if (in0->flags & 1) {
            orbit_ticks = --in0->timer;
            if (orbit_ticks >= 0) {
                motion->x.v = (rsin_8006A3A4(orbit_ticks << 7) << 7) + 0x03A00000;
            }
        }
        if (motion->y.v > 0x0477FFFF) {
            sprite->flags |= SPRITE_FLIP_X;
            motion->velocity_x.v = 0x80000;
            animation_descriptor = collection_actor_turn_frames;
            in0->state = 2;
        }
        if (animation_descriptor != 0) {
            select_record_entry_and_value_80034A1C(sprite, animation_descriptor, 0);
        }
        return;
    case 2:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            animation_descriptor = collection_actor_advance_frames;
        }
        if (motion->y.v > 0x048FFFFF) {
            tmpx = 3;
            animation_descriptor = collection_actor_stop_frames;
            motion->velocity_y.v = 0;
            in0->state = tmpx;
        }
        break;
    case 3:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            animation_descriptor = collection_actor_advance_frames;
        }
        if (motion->x.v > 0x03DFFFFF) {
            motion->velocity_z.v = -0x100000;
            animation_descriptor = collection_actor_jump_frames;
            in0->state = 4;
        }
        break;
    case 4:
        x_before_acceleration = motion->x.v;
        motion->velocity_z.v += 0x48000;
        if (x_before_acceleration > 0x041FFFFF) {
            motion->velocity_x.v = motion->velocity_z.v = 0;
            in0->scene.active = 1;
            in0->state = 5;
        }
        break;
    case 5:
        if (*player_callback == update_actor_with_interaction_state_802430A8) {
            in0->timer = 7;
            *player_callback = update_actor_movement_and_interaction_80243200;
            in0->scene.active = 0;
            in0->state = 6;
        }
        break;
    case 6:
        motion->velocity_x.v = (town_motion_state.x.v - motion->x.v) >> 1;
        motion->velocity_y.v = (town_motion_state.y.v - motion->y.v) >> 1;
        state6_v0 = town_motion_state.z.v + collection_actor_target_z_offset[0];
        state6_v1 = motion->z.v + 0x80000;
        state6_v0 -= state6_v1;
        motion->velocity_z.v = state6_v0 >> 1;
        add_motion_deltas_to_position_80245C10(motion);
        *player_callback = update_actor_movement_and_interaction_80243200;
        approach_ticks = --in0->timer;
        if (approach_ticks <= 0) {
            *player_callback = update_actor_movement_and_interaction_80243200;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            in0->state = 7;
        }
        break;
    case 7:
    case 8:
    case 9:
        motion->x.v = town_motion_state.x.v;
        motion->y.v = town_motion_state.y.v;
        motion->z.v = town_motion_state.z.v + collection_actor_target_z_offset[0] + (-0x80000);
        input += 4;
        if (*input & 0x20) {
            if (town_motion_state.z.w.i == 0) {
                if (in0->state == 9) {
                    tmpx = 0x100000;
                    animation_descriptor = collection_actor_launch_frames;
                    sequence->speed = tmpx;
                } else {
                    *player_callback = update_actor_position_and_interaction_802434B0;
                    motion->velocity_z.v = 0x100000;
                }
            } else {
                *player_callback = update_actor_movement_and_interaction_80243200;
            }
            if (in0->state == 9) {
                SD_Call_80058F88(0x700);
            }
            sequence->flags &= ~4;
            in0->state++;
        }
        break;
    case 10:
        velocity_component = (sequence->speed
            >> 0xC) * rsin_8006A3A4(sequence->angle);
        motion->velocity_x.v = velocity_component;
        velocity_component = ((0 - sequence->speed)
            >> 0xC) * rcos_8006A470(sequence->angle);
        motion->velocity_y.v = velocity_component;
        if (velocity_component > -0x40000) {
            motion->velocity_y.v = -0x40000;
        }
        sequence->angle -= sequence->angle_step >> 4;
        if (motion->z.v > 0) {
            sequence_flags = sequence->flags;
            if (!(sequence_flags & 4)) {
                sequence->flags = sequence_flags | 4;
                SD_Call_80058F88(0x701);
            }
            x_before_clamp = motion->x.v;
            motion->z.v = 0x200000;
            if (x_before_clamp <= 0x041FFFFF) {
                if (x_before_clamp > 0x03BFFFFF) {
                    clamped_x = 0x03B80000;
                    motion->x.v = clamped_x;
                } else if (x_before_clamp <= 0x03800000) {
                    motion->x.v = 0x03880000;
                }
            } else if (x_before_clamp > 0x04BFFFFF) {
                clamped_x = 0x04B80000;
                motion->x.v = clamped_x;
            } else if (x_before_clamp <= 0x04800000) {
                clamped_x = 0x04880000;
                motion->x.v = clamped_x;
            }
            sequence->angle = (0 - sequence->angle) >> 1;
        }
        if (motion->y.v <= 0x01E00000) {
            SD_Call_80058F88(0x1700);
            SD_Call_80058F88(0x1701);
            if (collection_round_item_counts[sequence->round_index] == 8) {
                loop_index = 1;
                /* BYTES: The scale waits in the local of the callback slot; the constant or a local of its own changes the code. */
                player_callback = (void *)ONE;
                in0->flags |= 1;
                do {
                    spawned_object = allocate_list_node_800374FC(0x136, &scene_object_factory_data);
                    if (spawned_object != NULL) {
                        spawned_primitive = spawned_object->sprite;
                        register_node_8003BC18(spawned_object, project_sprite_chain_8003C558);
                        spawned_primitive->color.word = COLOR_NEUTRAL;
                        spawned_primitive->scale_y = (s32)player_callback;
                        spawned_primitive->scale_x = (s32)player_callback;
                        follower = NODE_BODY(spawned_object);
                        follower->remaining = 0x78;
                        follower->motion = motion;
                        spawned_object->update_callback = old_snowball_update_follower;
                        select_record_entry_and_value_80034A1C(spawned_primitive, collection_follower_sprite_frames, (s16)(loop_index * 4));
                    }
                } while (--loop_index >= 0);
            } else {
                in0->flags &= ~1;
            }
            animation_descriptor = collection_actor_round_end_frames;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            in0->timer = 0x14;
            in0->state = 0xB;
        }
        break;
    case 11:
        primitive_flags = sprite->flags;
        if ((primitive_flags & SPRITE_ANIM_DONE) && (in0->timer > 0)) {
            animation_descriptor = collection_actor_walk_frames;
            sprite->flags = primitive_flags | SPRITE_ANIM_PAUSED;
        }
        current_x = motion->x.v;
        x_limit_flags_or_phase = 0x03A00000;
        if (current_x > x_limit_flags_or_phase) {
            x_limit_flags_or_phase = sprite->flags & ~SPRITE_FLIP_X;
        } else {
            x_limit_flags_or_phase = sprite->flags | SPRITE_FLIP_X;
        }
        sprite->flags = x_limit_flags_or_phase;
        current_y = motion->y.v;
        motion->y.v = ((0x01E00000 - current_y) >> 1) + current_y;
        return_ticks = --in0->timer;
        if ((return_ticks << 0x10) == 0) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            current_x = motion->x.v;
            if (current_x > 0x03A80000) {
                motion->velocity_x.v = -0x80000;
            } else if (current_x <= 0x0397FFFF) {
                motion->velocity_x.v = 0x80000;
            } else {
                animation_descriptor = collection_actor_stop_frames;
                motion->velocity_x.v = 0;
                motion->x.v = 0x03A00000;
            }
        }
        if (motion->x.v >= 0x3BC0000 && motion->x.v <= 0x4840000) {
            motion->z.v = 0;
        } else {
            motion->z.v = 0x200000;
        }
        abs_v1 = 0xFC600000;
        delta = motion->x.v + abs_v1;
        if ((abs(delta)) <= 0x80000) {
            if (in0->timer < 0) {
                sequence->flags |= 2;
                motion->velocity_z.v = 0;
                motion->velocity_y.v = 0;
                motion->velocity_x.v = 0;
                in0->state = 0;
                break;
            }
        }
        break;
    case 0xFF:
        count_sum_or_color = 0;
        loop_index = 7;
        count_cursor = &collection_round_item_counts[7];
        do {
            slot_count = *count_cursor;
            count_cursor -= 1;
            loop_index -= 1;
            count_sum_or_color += slot_count;
        } while (loop_index >= 0);
        if ((old_snowball_best_score < count_sum_or_color) || (count_sum_or_color == 0x40)) {
            old_snowball_best_score = count_sum_or_color;
            set_resident_bit_80050BFC(0x5DA);
        } else {
            clear_resident_bit_80050BD8(0x5DA);
        }
        animation_descriptor = collection_actor_walk_frames;
        motion->velocity_y.v = 0x80000;
        in0->timer = 0x1E;
        in0->state++;
    /* fallthrough */
    case 0x100:
    case 0x102:
        high_phase_ticks = --in0->timer;
        if (high_phase_ticks <= 0) {
            motion->velocity_y.v = 0;
            motion->velocity_z.v = -0x100000;
            in0->state++;
        }
        break;
    case 0x101:
    case 0x103:
        motion->velocity_z.v += 0x20000;
        if (motion->z.v > 0x1FFFFF) {
            motion->z.v = 0x200000;
            motion->velocity_z.v = 0;
            in0->state++;
        }
        break;
    case 0x104:
        animation_descriptor = collection_actor_turn_frames;
        next_state = phase + 1;
        in0->state = next_state;
        break;
    case 0x105:
        animation_descriptor = collection_actor_stop_frames;
        next_state = phase + 1;
        in0->state = next_state;
        break;
    case 0x106:
        animation_descriptor = collection_actor_advance_frames;
        next_state = phase + 1;
        in0->state = next_state;
        break;
    case 0x107:
        count_sum_or_color = 0xC0C0C0;
        motion->velocity_y.v = -0x80000;
        primitive_flags = sprite->flags;
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->color.word = count_sum_or_color;
        primitive_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->flags = primitive_flags;
        animation_descriptor = collection_actor_fadeout_frames; in0->state++;
        break;
    case 0x108:
        sprite->color.word += 0xFFF7F7F8;
        if (sprite->color.c.r < 0x11U) {
            in0->state++;
        }
        break;
    case 0x109:
        unlink_scene_list_node_8023FB18(in0);
        flags = &NODE_HEADER(in0)->flags;
        *flags |= NODE_REMOVE;
        scene_object_flags |= 0x8000;
        return;
    }
    if (animation_descriptor != 0) {
        select_record_entry_and_value_80034A1C(sprite, animation_descriptor, 0);
    }
}
