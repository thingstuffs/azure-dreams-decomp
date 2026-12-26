#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/data.h"
#include "town/map/variant_data.h"
#define AZ_FOREIGN_LOCAL_RAND_80071494
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#undef AZ_FOREIGN_LOCAL_RAND_80071494

extern s32 rand_80071494(); /* rand_80071494 is rand(). It is declared without a prototype because the extra arguments some calls pass are needed to match. */

/* A mole of the older mole game: moves it, then runs its ten states. */
void old_mole_update_mole(TownObjectRecord *obj, ObjectPosition *motion, SpriteFrameState *sprite) {
    FallingSceneController *aux;
    u16 scale_x[6];
    u16 scale_y[6];
    s32 a0;
    s32 a1;
    s16 flag;
    s16 phase_u16;
    s16 mode;

    aux = obj->tail.falling.owner;
    __builtin_memcpy(scale_x, falling_timed_object_hit_scale_x_table, sizeof(scale_x));
    __builtin_memcpy(scale_y, falling_timed_object_hit_scale_y_table, sizeof(scale_y));

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    obj->tail.falling.timer--;
    aux->flags |= MOLE_GAME_MOLE_ALIVE;

    switch (obj->phase) {
    case MOLE_BEGIN:
    {
        s32 state0_flag;
        a1 = rand_80071494() & 0xF;
        if (aux->count >= 25) {
            a1 = rand_80071494() & 7;
            a0 = a1 + 14;
        } else {
            if (aux->count >= 19) {
                if (a1 < 3)
                    goto state0_small;
                state0_flag = a1 < 5;
            } else if (aux->count >= 7) {
                if (a1 < 4)
                    goto state0_small;
                state0_flag = a1 < 8;
            } else {
                if (a1 < 6) {
state0_small:
                    a1 = -rand_80071494() & 3;
                    goto state0_finish;
                }
                state0_flag = a1 < 7;
            }
            a0 = a1 + 14;
            if (state0_flag) {
                a1 = (rand_80071494(a0, a1) % 23) + 44;
state0_finish:
                a0 = a1 + 14;
            }
        }
        obj->tail.falling.timer = a0;
        obj->tail.falling.step_duration = a0;
        motion->velocity_y.v = -0x400000 / (s16)obj->tail.falling.timer;
        if (obj->tail.falling.path < 2)
            sprite->flags |= SPRITE_FLIP_X;
        if (obj->tail.falling.path & 1) {
            sprite->depth_bias = -256;
            motion->velocity_y.v = -motion->velocity_y.v;
        } else {
            sprite->depth_bias = -64;
            select_record_entry_and_value_80034A1C(sprite, falling_timed_object_vertical_frames, 0);
        }
        obj->phase = MOLE_TUNNEL_1;
        break;
    }

    case MOLE_TUNNEL_1:
    {
        s32 case1_value;
        if ((s16)obj->tail.falling.timer <= 0) {
            motion->velocity_y.v = 0;
            phase_u16 = obj->tail.falling.step_duration;
            case1_value = 0x800000 / (s16)(phase_u16 * 2);
            obj->tail.falling.timer = phase_u16 * 2;
            motion->velocity_x.v = case1_value;
            if (obj->tail.falling.path < 2)
                motion->velocity_x.v = -case1_value;
            select_record_entry_and_value_80034A1C(sprite, falling_timed_object_horizontal_frames, 0);
            obj->phase = MOLE_TUNNEL_2;
            break;
        }
        break;
    }

    case MOLE_TUNNEL_2:
    {
        if ((s16)obj->tail.falling.timer <= 0) {
            obj->tail.falling.timer = obj->tail.falling.step_duration;
            mode = obj->tail.falling.path;
            a1 = -0x400000 / (s16)obj->tail.falling.timer;
            if (mode & 1) {
                a0 = a1;
                if (mode != 1)
                    a0 = -a1;
                motion->velocity_x.v = a0;
                motion->velocity_y.v = 0;
            } else {
                motion->velocity_x.v = 0;
                motion->velocity_y.v = a1;
            }
            obj->phase = MOLE_TUNNEL_3;
            break;
        }
        break;
    }

    case MOLE_TUNNEL_3:
        if ((s16)obj->tail.falling.timer <= 0) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
            motion->y.v -= WORLD_UNITS(4);
            sprite->frame_entry = falling_timed_object_frames;
            sprite->source = falling_timed_object_sprite_source[0];
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            if (rand_80071494() & 7) {
                /* BYTES: obj->tail.falling.timer is stored twice as in the original; the read between the stores keeps the first one. */
                obj->tail.falling.timer = 16;
                obj->tail.falling.timer = obj->tail.falling.step_duration;
                motion->velocity_z.v = (-0x700000 - motion->z.v) / (s16)obj->tail.falling.timer;
                obj->phase = MOLE_RISE;
            } else {
                s32 pos;
                s32 acceleration;
                obj->tail.falling.timer = 12;
                acceleration = (rand_80071494() & 0xFF) << 12;
                pos = motion->z.v;
                pos += 0x580000;
                acceleration -= pos;
                acceleration /= (s16)obj->tail.falling.timer;
                motion->velocity_z.v = acceleration;
                obj->phase = MOLE_PEEP;
            }
            break;
        }
        break;

    case MOLE_RISE:
        if (motion->z.v <= WORLD_UNITS(-88) &&
            !(obj->tail.falling.flags & MOLE_CAN_BE_HIT)) {
            sprite->depth_bias = 0;
            obj->creation_argument.script = devkit_mole_empty_interaction_script;
            obj->tail.falling.flags |= MOLE_CAN_BE_HIT;
            func_8023FA58(obj, motion, falling_timed_object_collision_bounds);
            aux->level++;
        }
        if ((s16)obj->tail.falling.timer == 3) {
            sprite->frame_entry = falling_timed_object_frames;
            sprite->source = falling_timed_object_sprite_source[0];
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        if ((s16)obj->tail.falling.timer <= 0) {
            motion->velocity_z.v = 0;
            obj->phase = MOLE_UP;
            obj->tail.falling.timer = (s16)obj->tail.falling.step_duration * 2 + 20;
        }
        break;

    case MOLE_PEEP:
        if ((s16)obj->tail.falling.timer <= 0) {
            obj->tail.falling.timer = 6;
            motion->velocity_z.v = (-0x280000 - motion->z.v) /
                obj->tail.falling.timer;
            obj->phase = MOLE_PEEP_BACK;
        }
        break;

    case MOLE_PEEP_BACK:
        if ((s16)obj->tail.falling.timer <= 0) {
            obj->tail.falling.timer = 8;
            motion->velocity_z.v = (-0x700000 - motion->z.v) / obj->tail.falling.timer;
            obj->phase = MOLE_RISE;
            break;
        }
        break;

    case MOLE_UP:
    {
        if ((s16)obj->tail.falling.timer <= 0) {
            if (obj->tail.falling.path & 1) {
                select_record_entry_and_value_80034A1C(sprite, falling_timed_object_horizontal_frames, 0);
            } else {
                sprite->depth_bias = 64;
                select_record_entry_and_value_80034A1C(sprite, falling_timed_object_vertical_frames, 0);
            }
            obj->tail.falling.flags &= 0xFFFF & ~MOLE_CAN_BE_HIT;
            aux->flags &= 0xFFFF & ~MOLE_GAME_NONE_MISSED;
            flag = (u16)obj->tail.falling.path;
            obj->tail.falling.timer = 8;
            a1 = -0x80000;
            if (flag & 1) {
                a0 = a1;
                if (flag != 1)
                    a0 = 0x80000;
                motion->velocity_x.v = a0;
                motion->velocity_y.v = 0;
            } else {
                motion->velocity_x.v = 0;
                motion->velocity_y.v = a1;
            }
            obj->phase = MOLE_LEAVE;
        }
        break;
    }

    case MOLE_LEAVE:
        if ((s16)obj->tail.falling.timer <= 0) {
            unlink_scene_list_node_8023FB18(obj);
            if (obj->spawn_entry != 0)
                obj->spawn_entry->active = 0;
            func_80050D68(obj);
            {
                u16 *flags = &NODE_HEADER(obj)->flags;
                *flags |= NODE_REMOVE;
            }
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
        break;

    case MOLE_HIT:
    {
        s32 duration_or_timer;
        duration_or_timer = (s16)obj->tail.falling.timer;
        if (duration_or_timer == 1) {
            SD_Call_80058F88(0x512);
            duration_or_timer = (s16)obj->tail.falling.timer;
        }
        if (duration_or_timer < 6) {
            sprite->scale_x = scale_x[duration_or_timer];
            sprite->scale_y = scale_y[(s16)obj->tail.falling.timer];
        }
        if ((s16)obj->tail.falling.timer <= 0)
            obj->phase = MOLE_LEAVE;
        break;
    }
    default:
        break;
    }

    advance_sprite_animation_and_textures_8003EA54(sprite);
    if ((obj->tail.falling.flags & MOLE_CAN_BE_HIT) && test_three_axis_box_overlap_80252550(falling_timed_object_collision_bounds, motion) != 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        obj->tail.falling.owner->value++;
        obj->tail.falling.flags &= 0xFFFF & ~MOLE_CAN_BE_HIT;
        sprite->frame_entry = falling_timed_object_frames;
        sprite->source = falling_timed_object_sprite_source[0];
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        obj->tail.falling.timer = 14;
        obj->phase = MOLE_HIT;
    }
}
