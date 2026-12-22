#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/data.h"
#include "town/map/variant_data.h"
#define AZ_FOREIGN_LOCAL_FUNC_80071494
#include "town/devkit/old_minigame_imports.h"
#undef AZ_FOREIGN_LOCAL_FUNC_80071494

extern s32 func_80071494(); /* func_80071494 is rand(). It is declared without a prototype because the extra arguments some calls pass are needed to match. */

/* The selected entry starts at falling_timed_object_frames. Its next word supplies the sprite source. */
extern struct {
    void *source;
    u8 trailing_data[8];
} D_8028E56C;

/* Per-frame step for the town cutscene actor: integrate its motion, then run its ten-state dispatch. */
void animate_falling_timed_object(FallingTimedSceneObject *obj, ObjectPosition *motion, SpriteFrameState *sprite) {
    FallingSceneController *aux;
    u16 table[14];
    s32 a0;
    s32 a1;
    s32 value;
    s32 flag;
    s16 phase_u16;
    u16 mode;

    aux = obj->owner;
    __builtin_memcpy(table, falling_timed_object_hit_scale_x_table, 12);
    __builtin_memcpy(&table[8], falling_timed_object_hit_scale_y_table, 12);

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    obj->timer--;
    aux->flags |= 1;

    switch (obj->state) {
    case 0:
    {
        s32 state0_flag;
        a1 = func_80071494() & 0xF;
        if (aux->count >= 25) {
            a1 = func_80071494() & 7;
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
                    a1 = -func_80071494() & 3;
                    goto state0_finish;
                }
                state0_flag = a1 < 7;
            }
            a0 = a1 + 14;
            if (state0_flag) {
                a1 = (func_80071494(a0, a1) % 23) + 44;
state0_finish:
                a0 = a1 + 14;
            }
        }
        obj->timer = a0;
        obj->step_duration = a0;
        motion->velocity_y.v = -0x400000 / (s16)obj->timer;
        if (obj->phase < 2)
            sprite->flags |= SPRITE_FLIP_X;
        if (obj->phase & 1) {
            sprite->depth_bias = -256;
            motion->velocity_y.v = -motion->velocity_y.v;
        } else {
            sprite->depth_bias = -64;
            func_80034A1C(sprite, falling_timed_object_vertical_frames, 0);
        }
        obj->state = 1;
        break;
    }

    case 1:
    {
        s32 case1_value;
        if ((s16)obj->timer <= 0) {
            motion->velocity_y.v = 0;
            phase_u16 = obj->step_duration;
            case1_value = 0x800000 / (s16)(phase_u16 * 2);
            obj->timer = phase_u16 * 2;
            motion->velocity_x.v = case1_value;
            if (obj->phase < 2)
                motion->velocity_x.v = -case1_value;
            func_80034A1C(sprite, falling_timed_object_horizontal_frames, 0);
            obj->state = 2;
            break;
        }
        break;
    }

    case 2:
    {
        u16 duration_or_timer;
        if ((s16)obj->timer <= 0) {
            duration_or_timer = obj->step_duration;
            obj->timer = duration_or_timer;
            mode = obj->phase;
            value = -0x400000 / (s16)duration_or_timer;
            if (mode & 1) {
                if ((s16)mode == 1)
                    a0 = value;
                else
                    a0 = -value;
                motion->velocity_x.v = a0;
                motion->velocity_y.v = 0;
            } else {
                motion->velocity_x.v = 0;
                motion->velocity_y.v = value;
            }
            obj->state = 3;
            break;
        }
        break;
    }

    case 3:
        if ((s16)obj->timer <= 0) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
            motion->y.v -= 0x40000;
            sprite->frame_entry = falling_timed_object_frames;
            sprite->source = D_8028E56C.source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            if (func_80071494() & 7) {
                u16 duration;
                /* BYTES: obj->timer is stored twice as in the original; the read between the stores keeps the first one. */
                obj->timer = 16;
                duration = obj->step_duration;
                obj->timer = duration;
                motion->velocity_z.v = (-0x700000 - motion->z.v) / ((s16)duration);
                obj->state = 4;
            } else {
                s32 pos;
                s32 acceleration;
                obj->timer = 12;
                acceleration = (func_80071494() & 0xFF) << 12;
                pos = motion->z.v;
                pos += 0x580000;
                acceleration -= pos;
                acceleration /= (s16)obj->timer;
                motion->velocity_z.v = acceleration;
                obj->state = 5;
            }
            break;
        }
        break;

    case 4:
        if (motion->z.v <= -0x580000 &&
            !(obj->flags & 2)) {
            sprite->depth_bias = 0;
            obj->unk_48 = D_805266D8;
            obj->flags |= 2;
            func_8023FA58(obj, motion, falling_timed_object_collision_bounds);
            aux->level++;
        }
        if ((s16)obj->timer == 3) {
            sprite->frame_entry = falling_timed_object_frames;
            sprite->source = D_8028E56C.source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        if ((s16)obj->timer <= 0) {
            motion->velocity_z.v = 0;
            obj->state = 7;
            obj->timer = (s16)obj->step_duration * 2 + 20;
        }
        break;

    case 5:
        if ((s16)obj->timer <= 0) {
            obj->timer = 6;
            motion->velocity_z.v = (-0x280000 - motion->z.v) /
                obj->timer;
            obj->state = 6;
        }
        break;

    case 6:
        if ((s16)obj->timer <= 0) {
            obj->timer = 8;
            motion->velocity_z.v = (-0x700000 - motion->z.v) / obj->timer;
            obj->state = 4;
            break;
        }
        break;

    case 7:
    {
        SpriteFrameState *call_out;
        if ((s16)obj->timer <= 0) {
            call_out = sprite;
            if (obj->phase & 1) {
                value = (s32)falling_timed_object_horizontal_frames;
            } else {
                sprite->depth_bias = 64;
                value = (s32)falling_timed_object_vertical_frames;
            }
            func_80034A1C(call_out, (void *)value, 0);
            obj->flags &= 0xFFFD;
            aux->flags &= 0xFFFB;
            flag = (u16)obj->phase;
            obj->timer = 8;
            a1 = -0x80000;
            if (flag & 1) {
                a0 = a1;
                if ((s16)flag != 1)
                    a0 = 0x80000;
                motion->velocity_x.v = a0;
                motion->velocity_y.v = 0;
            } else {
                motion->velocity_x.v = 0;
                motion->velocity_y.v = a1;
            }
            obj->state = 8;
        }
        break;
    }

    case 8:
        if ((s16)obj->timer <= 0) {
            func_8023FB18(obj);
            if (obj->spawn_entry != 0)
                obj->spawn_entry->active = 0;
            func_80050D68(obj);
            {
                u16 *flags = &NODE_HEADER(obj)->flags;
                *flags |= 0x8000;
            }
            scene_object_flags |= 0x8000;
        }
        break;

    case 9:
    {
        s32 duration_or_timer;
        duration_or_timer = (s16)obj->timer;
        if (duration_or_timer == 1) {
            func_80058F88(0x512);
            duration_or_timer = (s16)obj->timer;
        }
        if (duration_or_timer < 6) {
            sprite->scale_x = table[duration_or_timer];
            sprite->scale_y = table[(s16)obj->timer + 8];
        }
        if ((s16)obj->timer <= 0)
            obj->state = 8;
        break;
    }
    default:
        break;
    }

    func_8003EA54(sprite);
    if ((obj->flags & 2) && func_80252550(falling_timed_object_collision_bounds, motion) != 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        obj->owner->value++;
        obj->flags &= 0xFFFD;
        sprite->frame_entry = falling_timed_object_frames;
        sprite->source = D_8028E56C.source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        obj->timer = 14;
        obj->state = 9;
    }
}
