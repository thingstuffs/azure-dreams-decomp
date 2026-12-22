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

/* Advances the object's motion sequence, switches animations, spawns effects, and handles its exit. */
void update_collection_actor(TownCollectionActor *in0, ObjectPosition *motion, SpriteFrameState *in2) {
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
    s32 state4_v0;
    s32 state4_a1;
    s32 high_v0;
    register s32 abs_v1;
    s32 state6_v0;
    s32 state6_v1;
    s32 orbit_ticks;
    u16 approach_ticks;
    u16 high_phase_ticks;
    u16 return_ticks;
    u16 phase_before_increment;
    u16 sequence_flags;
    u16 primitive_flags;
    u16 *flags;
    s32 floor_height;
    ObjectNodeHeader *spawned_object;
    CollectionScoreFollower *follower;
    TownCollectionSequence *sequence;
    SpriteFrameState *spawned_primitive;
    SpriteFrameState *primitive = in2;
    s32 *input;
    s32 *animation_or_scale;

    animation_descriptor = 0;
    sequence = NULL;
    floor_height = func_8025E01C(motion);
    input = (s32 *)&D_8012F130;
    animation_or_scale = &collection_round_work.animation;
    if (in0->state < 0xFF) {
        sequence = in0->sequence;
        if (sequence->state == 0xFF) {
            in0->state = 0xFF;
        }
        func_80245C10(motion);
    } else {
        func_80245C10(motion);
    }
    if (motion->z.w.i >= floor_height) {
        motion->z.w.i = floor_height;
        func_8003EA54(primitive);
    } else {
        func_8003EA54(primitive);
    }
    phase = in0->state;
    switch (phase) {
    case 0:
        motion->x.v = 0x03A00000;
        motion->y.v = 0x01E00000;
        motion->z.w.i = func_8025E01C(motion);
        in0->timer = 0x40U;
        in0->scene.active = 0;
        in0->state = 1;
    /* fallthrough */
    case 1:
        if (primitive->flags & SPRITE_ANIM_DONE) {
            motion->velocity_y.v = 0x80000;
            animation_descriptor = collection_actor_walk_frames;
        }
        if (in0->flags & 1) {
            orbit_ticks = in0->timer - 1;
            in0->timer = orbit_ticks;
            if ((s16) orbit_ticks >= 0) {
                motion->x.v = (s32) ((func_8006A3A4((s16) orbit_ticks << 7) << 7) + 0x03A00000);
            }
        }
        if (motion->y.v > 0x0477FFFF) {
            primitive->flags = (u16) (primitive->flags | SPRITE_FLIP_X);
            motion->velocity_x.v = 0x80000;
            animation_descriptor = collection_actor_turn_frames;
            in0->state = 2;
        }
        if (animation_descriptor != 0) {
            func_80034A1C(primitive, animation_descriptor, 0);
        }
        return;
    case 2:
        if (primitive->flags & SPRITE_ANIM_DONE) {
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
        if (primitive->flags & SPRITE_ANIM_DONE) {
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
        state4_a1 = 0x48000;
        state4_v0 = motion->velocity_z.v + state4_a1;
        motion->velocity_z.v = state4_v0;
        if (x_before_acceleration > 0x041FFFFF) {
            motion->velocity_z.v = 0;
            motion->velocity_x.v = 0;
            in0->scene.active = 1;
            in0->state = 5;
        }
        break;
    case 5:
        if (*animation_or_scale == (s32)D_802430A8) {
            in0->timer = 7U;
            *animation_or_scale = (s32)D_80243200;
            in0->scene.active = 0;
            in0->state = 6;
        }
        break;
    case 6:
        motion->velocity_x.v = ((s32) (town_motion_state.x.v - motion->x.v) >> 1);
        motion->velocity_y.v = ((s32) (town_motion_state.y.v - motion->y.v) >> 1);
        state6_v0 = town_motion_state.z.v + collection_actor_target_z_offset[0];
        state6_v1 = motion->z.v + 0x80000;
        state6_v0 -= state6_v1;
        motion->velocity_z.v = state6_v0 >> 1;
        func_80245C10(motion);
        *animation_or_scale = (s32)D_80243200;
        approach_ticks = in0->timer - 1;
        in0->timer = approach_ticks;
        if ((approach_ticks << 0x10) <= 0) {
            *animation_or_scale = (s32)D_80243200;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            in0->state = 7;
        }
        break;
    case 7:
    case 8:
    case 9:
        motion->x.v = (s32) town_motion_state.x.v;
        motion->y.v = (s32) town_motion_state.y.v;
        motion->z.v = (s32) (town_motion_state.z.v + collection_actor_target_z_offset[0] + 0xFFF80000);
        input += 4;
        if (*input & 0x20) {
            if (town_motion_state.z.w.i == 0) {
                if (in0->state == 9) {
                    tmpx = 0x100000;
                    animation_descriptor = collection_actor_launch_frames;
                    sequence->speed = tmpx;
                } else {
                    *animation_or_scale = (s32)D_802434B0;
                    motion->velocity_z.v = 0x100000;
                }
            } else {
                *animation_or_scale = (s32)D_80243200;
            }
            if (in0->state == 9) {
                func_80058F88(0x700);
            }
            sequence->flags = (u16)(sequence->flags & ~4);
            phase_before_increment = (u16)in0->state;
            in0->state = (s16) (phase_before_increment + 1);
        }
        break;
    case 10:
        velocity_component = (s32) (((s32) sequence->speed
            >> 0xC) * func_8006A3A4(sequence->angle));
        motion->velocity_x.v = velocity_component;
        velocity_component = ((s32) (0 - sequence->speed)
            >> 0xC) * func_8006A470(sequence->angle);
        motion->velocity_y.v = velocity_component;
        if (velocity_component > -0x40000) {
            motion->velocity_y.v = -0x40000;
        }
        sequence->angle = (sequence->angle
            - ((s32) ((u16)sequence->angle_step << 0x10) >> 0x14));
        if (motion->z.v > 0) {
            sequence_flags = sequence->flags;
            if (!(sequence_flags & 4)) {
                sequence->flags = (u16) (sequence_flags | 4);
                func_80058F88(0x701);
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
            sequence->angle = (s32) (0 - sequence->angle) >> 1;
        }
        if (motion->y.v <= 0x01E00000) {
            func_80058F88(0x1700);
            func_80058F88(0x1701);
            if (collection_round_item_counts[sequence->round_index] == 8) {
                loop_index = 1;
                animation_or_scale = (s32 *)0x1000;
                in0->flags = (s32) (in0->flags | 1);
                do {
                    spawned_object = func_800374FC(0x136, &scene_object_factory_data);
                    if (spawned_object != NULL) {
                        spawned_primitive = spawned_object->sprite;
                        func_8003BC18(spawned_object, score_sprite_draw_callback_address);
                        spawned_primitive->color.word = 0x808080;
                        spawned_primitive->scale_y = (s16)(s32)animation_or_scale;
                        spawned_primitive->scale_x = (s16)(s32)animation_or_scale;
                        follower = NODE_BODY(spawned_object);
                        follower->remaining = 0x78;
                        follower->motion = motion;
                        spawned_object->update_callback = D_80529080;
                        func_80034A1C(spawned_primitive, collection_follower_sprite_frames, (s16)(loop_index * 4));
                    }
                } while (--loop_index >= 0);
            } else {
                in0->flags = (s32) (in0->flags & ~1);
            }
            animation_descriptor = collection_actor_round_end_frames;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            in0->timer = 0x14U;
            in0->state = 0xB;
        }
        break;
    case 11:
        primitive_flags = primitive->flags;
        if ((primitive_flags & SPRITE_ANIM_DONE) && ((s16)in0->timer > 0)) {
            animation_descriptor = collection_actor_walk_frames;
            primitive->flags = (u16) (primitive_flags | SPRITE_ANIM_PAUSED);
        }
        current_x = motion->x.v;
        x_limit_flags_or_phase = 0x03A00000;
        if (current_x > x_limit_flags_or_phase) {
            x_limit_flags_or_phase = primitive->flags & ~SPRITE_FLIP_X;
        } else {
            x_limit_flags_or_phase = primitive->flags | SPRITE_FLIP_X;
        }
        primitive->flags = (u16)x_limit_flags_or_phase;
        current_y = motion->y.v;
        motion->y.v = (s32) (((s32) (0x01E00000 - current_y) >> 1) + current_y);
        return_ticks = in0->timer - 1;
        in0->timer = return_ticks;
        if ((return_ticks << 0x10) == 0) {
            primitive->flags = (u16) (primitive->flags & ~SPRITE_ANIM_PAUSED);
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
        if ((u32) (motion->x.v + 0xFC440000) <= 0xC80000U) {
            motion->z.v = 0;
        } else {
            motion->z.v = 0x200000;
        }
        abs_v1 = 0xFC600000;
        delta = motion->x.v + abs_v1;
        if ((abs(delta)) <= 0x80000) {
            if (((s32) (s16)in0->timer) < 0) {
                sequence->flags = (u16) (sequence->flags | 2);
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
        if ((collection_round_best_score < count_sum_or_color) || (count_sum_or_color == 0x40)) {
            collection_round_best_score = count_sum_or_color;
            func_80050BFC(0x5DA);
        } else {
            func_80050BD8(0x5DA);
        }
        animation_descriptor = collection_actor_walk_frames;
        motion->velocity_y.v = 0x80000;
        in0->timer = 0x1EU;
        in0->state = (s16) ((u16) in0->state + 1);
    /* fallthrough */
    case 0x100:
    case 0x102:
        high_phase_ticks = in0->timer - 1;
        in0->timer = high_phase_ticks;
        if ((high_phase_ticks << 0x10) <= 0) {
            motion->velocity_y.v = 0;
            motion->velocity_z.v = -0x100000;
            phase_before_increment = (u16)in0->state;
            in0->state = (s16) (phase_before_increment + 1);
        }
        break;
    case 0x101:
    case 0x103:
        high_v0 = motion->velocity_z.v + 0x20000;
        motion->velocity_z.v = high_v0;
        if (motion->z.v > 0x1FFFFF) {
            motion->z.v = 0x200000;
            motion->velocity_z.v = 0;
            phase_before_increment = (u16)in0->state;
            in0->state = (s16) (phase_before_increment + 1);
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
        primitive_flags = primitive->flags;
        primitive->tpage_abr = 0x60;
        primitive->color.word = count_sum_or_color;
        primitive_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        primitive->flags = primitive_flags;
        x_limit_flags_or_phase = (u16)in0->state;
        animation_descriptor = collection_actor_fadeout_frames;
        x_limit_flags_or_phase += 1;
        in0->state = (s16) x_limit_flags_or_phase;
        break;
    case 0x108:
        primitive->color.word = (s32) (primitive->color.word + 0xFFF7F7F8);
        if (primitive->color.c.r < 0x11U) {
            phase_before_increment = (u16)in0->state;
            in0->state = (s16) (phase_before_increment + 1);
        }
        break;
    case 0x109:
        func_8023FB18(in0);
        flags = &NODE_HEADER(in0)->flags;
        *flags |= 0x8000;
        scene_object_flags |= 0x8000;
        return;
    }
    if (animation_descriptor != 0) {
        func_80034A1C(primitive, animation_descriptor, 0);
    }
}
