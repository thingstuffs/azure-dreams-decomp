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
#include "shared/object_flags.h"


/* A target of the older snowball game: moves, fades and counts down by its state. */
void old_snowball_update_target(SnowballTargetBody *obj, ObjectPosition *motion, SpriteFrameState *part) {
    SnowballLaunchFrames launch;
    SpriteSourceEntry *next_frames;
    u16 sprite_flags;
    TownCollectionSequence *sequence;
    ObjectPosition *actor_position;

    sequence = obj->sequence;
    next_frames = 0;
    actor_position = sequence->actor_node->position;
    launch = scene_snowball_target_launch_animations;
    advance_sprite_animation_and_textures_8003EA54(part);
    add_motion_deltas_to_position_80245C10(motion);
    switch (obj->mode) {
    case SNOWBALL_TARGET_APPEARS:
        part->color.word += 0x101010;
        if ((u8)part->color.word >= 0xA0) {
            part->color.word = COLOR_NEUTRAL;
            part->flags = part->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            obj->mode++;
        }
        break;
    case SNOWBALL_TARGET_STANDS:
        if (obj->flags & 1) {
            next_frames = launch.frames[rand_80071494() % 3];
            motion->velocity_x.v = (((rand_80071494() & 0x7F) - 0x40) << 0xF);
            motion->velocity_z.v = -((rand_80071494() & 0xF) + 8) << 16;
            if (motion->velocity_x.v > 0) {
                part->flags |= SPRITE_FLIP_X;
            }
            motion->velocity_y.v = actor_position->velocity_y.v;
            obj->mode = SNOWBALL_TARGET_HIT;
        }
        if (sequence->state == SNOWBALL_NEXT_ROUND) {
            if (rand_80071494() & 1) {
                next_frames = scene_snowball_target_finish_frames_a;
            } else {
                next_frames = scene_snowball_target_finish_frames_b;
            }
            obj->mode = SNOWBALL_TARGET_LEAVES;
        }
        break;
    case SNOWBALL_TARGET_HIT:
    {
        s16 ground_height;

        motion->velocity_z.v += WORLD_UNITS(4);
        ground_height = func_8025E01C(motion);
        if (ground_height < motion->z.v) {
            motion->z.v = ground_height;
            motion->velocity_z.v = -motion->velocity_z.v >> 3;
        }
        if (part->flags & SPRITE_ANIM_DONE) {
            obj->timer = 0xA;
            if (part->frame_entry == scene_snowball_target_terminal_hit_frames) {
                part->color.word = 0xA0A0A0;
                part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                obj->mode = SNOWBALL_TARGET_HIT_FADES;
                break;
            }
            if (rand_80071494() & 1) {
                next_frames = scene_snowball_target_rebound_frames_a;
            } else {
                next_frames = scene_snowball_target_rebound_frames_b;
            }
            obj->mode++;
        }
        motion->velocity_x.v -= motion->velocity_x.v >> 3;
        motion->velocity_y.v -= motion->velocity_y.v >> 3;
        break;
    }
    case SNOWBALL_TARGET_REBOUND:
    {
        s16 ground_height;

        motion->velocity_z.v += WORLD_UNITS(4);
        ground_height = func_8025E01C(motion);
        if (ground_height < motion->z.v) {
            motion->z.v = ground_height;
            motion->velocity_z.v = -motion->velocity_z.v >> 3;
        }
        motion->velocity_x.v -= motion->velocity_x.v >> 3;
        motion->velocity_y.v -= motion->velocity_y.v >> 3;
        sprite_flags = part->flags;
        if (sprite_flags & SPRITE_ANIM_DONE) {
            part->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            part->color.word = 0xA0A0A0;
            obj->mode++;
        }
        break;
    }
    case SNOWBALL_TARGET_HIT_FADES:
        part->color.word -= 0x202020;
        if (motion->z.v > 0) {
            motion->velocity_z.v = 0;
            motion->z.v = 0;
        }
        if ((u8)part->color.word < 0x20) {
            part->color.word = 0;
        }
        if (sequence->state == SNOWBALL_ROLLED || --obj->timer <= 0) {
            obj->mode = SNOWBALL_TARGET_REMOVED;
        }
        break;
    case SNOWBALL_TARGET_LEAVES:
        part->color.word = 0xA0A0A0;
        part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        obj->mode++;
                        /* fall through */
    case SNOWBALL_TARGET_FADES:
        part->color.word -= 0x202020;
        if ((u8)part->color.word < 0x20U) {
            part->color.word = 0;
            obj->mode = SNOWBALL_TARGET_REMOVED;
        }
        break;
    case SNOWBALL_TARGET_REMOVED:
    {
        u16 *flags;

        flags = &NODE_HEADER(obj)->flags;
        /* BYTES: written through the member, the load of scene_object_flags moves before this store. */
        *flags |= NODE_REMOVE;
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        break;
    }
    }

    if (next_frames != 0) {
        select_record_entry_and_value_80034A1C(part, next_frames, 0);
        part->flags &= ~SPRITE_ANIM_DONE;
    }
}
