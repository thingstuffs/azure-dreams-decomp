#include "town/scene/animation.h"
#include "town/scene/motion/offset_queries.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "town/scene.h"
#include "town/scene/collection.h"
#include "town/minigame/snowball.h"
#include "shared/object_node.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"


/* Per-frame step for the town cutscene actor: dispatch its state and drive its motion, colour fade and timers. */
void step_cutscene_actor(SnowballTargetBody *obj, ObjectPosition *motion, SpriteFrameState *part) {
    SceneWordTriple scratch;
    s16 state;
    s32 result;
    s32 *scratch_words;
    s32 flag;
    u16 count;
    u16 ticks;
    TownCollectionSequence *sequence;
    ObjectPosition *target;
    s32 vel_x;
    s32 step_x;
    s32 pos_x;

    sequence = obj->sequence;
    scratch_words = scratch.word;
    flag = 0;
    target = sequence->owner->position;
    scratch = scene_snowball_target_launch_animations;
    func_8003EA54(part);
    func_80245C10(motion);
    state = obj->mode;

    switch (state) {
    case 0:
        part->color.word = (s32)(part->color.word + 0x101010);
        if ((u8)part->color.word >= 0xA0U) {
            part->color.word = 0x808080;
            part->flags = (u16)(part->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS)));
            obj->mode = (s16)((u16)obj->mode + 1);
        }
        break;
    case 1:
        if (obj->flags & 1) {
            result = func_80071494();
            flag = scratch_words[result % 3];
            motion->velocity_x.v = (((func_80071494() & 0x7F) - 0x40) << 0xF);
            motion->velocity_z.v = ((0 - ((func_80071494() & 0xF) + 8)) << 0x10);
            if (motion->velocity_x.v > 0) {
                part->flags = (u16)(part->flags | SPRITE_FLIP_X);
            }
            motion->velocity_y.v = target->velocity_y.v;
            obj->mode = 0x20;
        }
        if (sequence->state == 0xA) {
            s32 next_state;

            if (func_80071494() & 1) {
                flag = (s32)scene_snowball_target_finish_frames_a;
            } else {
                flag = (s32)scene_snowball_target_finish_frames_b;
            }
            next_state = 0x100;
            obj->mode = (s16)next_state;
        }
        break;
    case 0x20:
    {
        s16 floor_y;

        motion->velocity_z.v = (motion->velocity_z.v + 0x40000);
        floor_y = func_8025E01C(motion);
        if (floor_y < motion->z.v) {
            motion->z.v = (s32)floor_y;
            motion->velocity_z.v = ((s32)(0 - motion->velocity_z.v) >> 3);
        }
        if (part->flags & SPRITE_ANIM_DONE) {
            obj->timer = 0xA;
            if (part->frame_entry == scene_snowball_target_terminal_hit_frames) {
                part->color.word = 0xA0A0A0;
                part->flags = (u16)(part->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
                obj->mode = 0x22;
                break;
            }
            if (func_80071494() & 1) {
                flag = (s32)scene_snowball_target_rebound_frames_a;
            } else {
                flag = (s32)scene_snowball_target_rebound_frames_b;
            }
            obj->mode = (s16)((u16)obj->mode + 1);
        }
        pos_x = motion->velocity_x.v;
        vel_x = motion->velocity_y.v;
        step_x = pos_x >> 3;
        pos_x -= step_x;
        motion->velocity_x.v = pos_x;
        pos_x = vel_x >> 3;
        vel_x -= pos_x;
        motion->velocity_y.v = vel_x;
        break;
    }
    case 0x21:
    {
        s16 floor_y;

        motion->velocity_z.v = (motion->velocity_z.v + 0x40000);
        floor_y = func_8025E01C(motion);
        if (floor_y < motion->z.v) {
            motion->z.v = (s32)floor_y;
            motion->velocity_z.v = ((s32)(0 - motion->velocity_z.v) >> 3);
        }
        pos_x = motion->velocity_x.v;
        vel_x = motion->velocity_y.v;
        step_x = pos_x >> 3;
        pos_x -= step_x;
        motion->velocity_x.v = pos_x;
        pos_x = vel_x >> 3;
        vel_x -= pos_x;
        motion->velocity_y.v = vel_x;
        count = part->flags;
        if (count & SPRITE_ANIM_DONE) {
            part->flags = (u16)(count | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            part->color.word = 0xA0A0A0;
            obj->mode = (s16)((u16)obj->mode + 1);
        }
        break;
    }
    case 0x22:
        part->color.word = (s32)(part->color.word + 0xFFDFDFE0);
        if (motion->z.v > 0) {
            motion->velocity_z.v = 0;
            motion->z.v = 0;
        }
        if ((u8)part->color.word < 0x20U) {
            part->color.word = 0;
        }
        if ((sequence->state == 9) || (ticks = obj->timer - 1,
            obj->timer = ticks, ((ticks << 0x10) <= 0))) {
            obj->mode = 0xFFF;
        }
        break;
    case 0x100:
        part->color.word = 0xA0A0A0;
        part->flags = (u16)(part->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
        obj->mode = (s16)((u16)obj->mode + 1);
                        /* fall through */
    case 0x101:
        part->color.word = (s32)(part->color.word + 0xFFDFDFE0);
        if ((u8)part->color.word < 0x20U) {
            part->color.word = 0;
            obj->mode = 0xFFF;
        }
        break;
    case 0xFFF:
    {
        s32 global_flags;

        (*(u16 *)((u8 *)(obj) + (-2))) = (u16)((*(u16 *)((u8 *)(obj) + (-2))) | 0x8000);
        global_flags = scene_object_flags;
        global_flags |= 0x8000;
        scene_object_flags = global_flags;
        break;
    }
    }

    if (flag != 0) {
        func_80034A1C(part, flag, 0);
        part->flags = (u16)(part->flags & ~SPRITE_ANIM_DONE);
    }
}
