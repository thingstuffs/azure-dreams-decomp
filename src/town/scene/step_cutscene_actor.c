#include "town/scene/animation.h"
#include "town/scene/motion/offset_queries.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "town/scene.h"
#include "town/scene/collection.h"
#include "town/minigame/snowball.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"


/* Per-frame step for the town cutscene actor: dispatch its state and drive its motion, colour fade and timers. */
void step_cutscene_actor(SnowballTargetBody *obj, ObjectPosition *motion, SpriteFrameState *part) {
    SceneWordTriple scratch;
    s32 flag;
    u16 count;
    TownCollectionSequence *sequence;
    ObjectPosition *target;

    sequence = obj->sequence;
    flag = 0;
    target = sequence->owner->position;
    scratch = scene_snowball_target_launch_animations;
    advance_sprite_animation_and_textures_8003EA54(part);
    add_motion_deltas_to_position_80245C10(motion);
    switch (obj->mode) {
    case 0:
        part->color.word += 0x101010;
        if ((u8)part->color.word >= 0xA0) {
            part->color.word = COLOR_NEUTRAL;
            part->flags = part->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            obj->mode++;
        }
        break;
    case 1:
        if (obj->flags & 1) {
            flag = scratch.word[rand_80071494() % 3];
            motion->velocity_x.v = (((rand_80071494() & 0x7F) - 0x40) << 0xF);
            motion->velocity_z.v = -((rand_80071494() & 0xF) + 8) << 16;
            if (motion->velocity_x.v > 0) {
                part->flags |= SPRITE_FLIP_X;
            }
            motion->velocity_y.v = target->velocity_y.v;
            obj->mode = 0x20;
        }
        if (sequence->state == 0xA) {
            if (rand_80071494() & 1) {
                flag = (s32)scene_snowball_target_finish_frames_a;
            } else {
                flag = (s32)scene_snowball_target_finish_frames_b;
            }
            obj->mode = 0x100;
        }
        break;
    case 0x20:
    {
        s16 floor_y;

        motion->velocity_z.v += 0x40000;
        floor_y = func_8025E01C(motion);
        if (floor_y < motion->z.v) {
            motion->z.v = floor_y;
            motion->velocity_z.v = -motion->velocity_z.v >> 3;
        }
        if (part->flags & SPRITE_ANIM_DONE) {
            obj->timer = 0xA;
            if (part->frame_entry == scene_snowball_target_terminal_hit_frames) {
                part->color.word = 0xA0A0A0;
                part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                obj->mode = 0x22;
                break;
            }
            if (rand_80071494() & 1) {
                flag = (s32)scene_snowball_target_rebound_frames_a;
            } else {
                flag = (s32)scene_snowball_target_rebound_frames_b;
            }
            obj->mode++;
        }
        motion->velocity_x.v -= motion->velocity_x.v >> 3;
        motion->velocity_y.v -= motion->velocity_y.v >> 3;
        break;
    }
    case 0x21:
    {
        s16 floor_y;

        motion->velocity_z.v += 0x40000;
        floor_y = func_8025E01C(motion);
        if (floor_y < motion->z.v) {
            motion->z.v = floor_y;
            motion->velocity_z.v = -motion->velocity_z.v >> 3;
        }
        motion->velocity_x.v -= motion->velocity_x.v >> 3;
        motion->velocity_y.v -= motion->velocity_y.v >> 3;
        count = part->flags;
        if (count & SPRITE_ANIM_DONE) {
            part->flags = count | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            part->color.word = 0xA0A0A0;
            obj->mode++;
        }
        break;
    }
    case 0x22:
        part->color.word -= 0x202020;
        if (motion->z.v > 0) {
            motion->velocity_z.v = 0;
            motion->z.v = 0;
        }
        if ((u8)part->color.word < 0x20) {
            part->color.word = 0;
        }
        if (sequence->state == 9 || --obj->timer <= 0) {
            obj->mode = 0xFFF;
        }
        break;
    case 0x100:
        part->color.word = 0xA0A0A0;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        obj->mode++;
                        /* fall through */
    case 0x101:
        part->color.word -= 0x202020;
        if ((u8)part->color.word < 0x20U) {
            part->color.word = 0;
            obj->mode = 0xFFF;
        }
        break;
    case 0xFFF:
    {
        u16 *flags;

        flags = &NODE_HEADER(obj)->flags;
        /* BYTES: written through the member, the load of scene_object_flags moves before this store. */
        *flags |= NODE_REMOVE;
        scene_object_flags |= 0x8000;
        break;
    }
    }

    if (flag != 0) {
        select_record_entry_and_value_80034A1C(part, flag, 0);
        part->flags &= ~SPRITE_ANIM_DONE;
    }
}
