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
void old_snowball_update_target(SnowballTargetBody *obj, ObjectPosition *position, SpriteFrameState *sprite) {
    SnowballLaunchFrames launch;
    SpriteSourceEntry *next_frames;
    u16 sprite_flags;
    TownCollectionSequence *sequence;
    ObjectPosition *actor_position;

    sequence = obj->sequence;
    next_frames = NULL;
    actor_position = sequence->actor_node->position;
    launch = scene_snowball_target_launch_animations;
    old_minigame_advance_sprite_animation_and_textures(sprite);
    old_minigame_add_motion_deltas_to_position(position);
    switch (obj->target_state) {
    case SNOWBALL_TARGET_APPEARS:
        sprite->color.word += 0x101010;
        if ((u8)sprite->color.word >= 0xA0) {
            sprite->color.word = COLOR_NEUTRAL;
            sprite->flags &= ~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            obj->target_state++;
        }
        break;
    case SNOWBALL_TARGET_STANDS:
        if (obj->flags & SNOWBALL_TARGET_STRUCK) {
            next_frames = launch.frames[old_minigame_rand() % SNOWBALL_LAUNCH_CHOICES];
            position->velocity_x.v = (((old_minigame_rand() & 0x7F) - 0x40) << 15);
            position->velocity_z.v = -((old_minigame_rand() & 0xF) + 8) << 16;
            if (position->velocity_x.v > 0) {
                sprite->flags |= SPRITE_FLIP_X;
            }
            position->velocity_y.v = actor_position->velocity_y.v;
            obj->target_state = SNOWBALL_TARGET_HIT;
        }
        if (sequence->state == SNOWBALL_NEXT_ROUND) {
            if (old_minigame_rand() & 1) {
                next_frames = scene_snowball_target_finish_frames_a;
            } else {
                next_frames = scene_snowball_target_finish_frames_b;
            }
            obj->target_state = SNOWBALL_TARGET_LEAVES;
        }
        break;
    case SNOWBALL_TARGET_HIT: {
        s16 ground_height;

        position->velocity_z.v += WORLD_UNITS(4);
        ground_height = old_minigame_query_ground_height(position);
        if (ground_height < position->z.v) {
            position->z.v = ground_height;
            position->velocity_z.v = -position->velocity_z.v >> 3;
        }
        if (sprite->flags & SPRITE_ANIM_DONE) {
            obj->hit_fade_ticks = 10;
            if (sprite->frame_entry == scene_snowball_target_terminal_hit_frames) {
                sprite->color.word = SNOWBALL_TARGET_FADE_COLOR;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                obj->target_state = SNOWBALL_TARGET_HIT_FADES;
                break;
            }
            if (old_minigame_rand() & 1) {
                next_frames = scene_snowball_target_rebound_frames_a;
            } else {
                next_frames = scene_snowball_target_rebound_frames_b;
            }
            obj->target_state++;
        }
        position->velocity_x.v -= position->velocity_x.v >> 3;
        position->velocity_y.v -= position->velocity_y.v >> 3;
        break;
    }
    case SNOWBALL_TARGET_REBOUND: {
        s16 ground_height;

        position->velocity_z.v += WORLD_UNITS(4);
        ground_height = old_minigame_query_ground_height(position);
        if (ground_height < position->z.v) {
            position->z.v = ground_height;
            position->velocity_z.v = -position->velocity_z.v >> 3;
        }
        position->velocity_x.v -= position->velocity_x.v >> 3;
        position->velocity_y.v -= position->velocity_y.v >> 3;
        sprite_flags = sprite->flags;
        if (sprite_flags & SPRITE_ANIM_DONE) {
            sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            sprite->color.word = SNOWBALL_TARGET_FADE_COLOR;
            obj->target_state++;
        }
        break;
    }
    case SNOWBALL_TARGET_HIT_FADES:
        sprite->color.word -= 0x202020;
        if (position->z.v > 0) {
            position->velocity_z.v = 0;
            position->z.v = 0;
        }
        if ((u8)sprite->color.word < 0x20) {
            sprite->color.word = 0;
        }
        if (sequence->state == SNOWBALL_ROLLED || --obj->hit_fade_ticks <= 0) {
            obj->target_state = SNOWBALL_TARGET_REMOVED;
        }
        break;
    case SNOWBALL_TARGET_LEAVES:
        sprite->color.word = SNOWBALL_TARGET_FADE_COLOR;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        obj->target_state++;
                        /* fall through */
    case SNOWBALL_TARGET_FADES:
        sprite->color.word -= 0x202020;
        if ((u8)sprite->color.word < 0x20U) {
            sprite->color.word = 0;
            obj->target_state = SNOWBALL_TARGET_REMOVED;
        }
        break;
    case SNOWBALL_TARGET_REMOVED:
        /* BYTES: written through the member, the load of scene_object_flags moves before this store. */
        NODE_SET_REMOVE(obj);
        scene_object_flags |= OBJECT_REMOVE_PENDING;
        break;
    }

    if (next_frames != NULL) {
        old_minigame_select_sprite_source_entry(sprite, next_frames, 0);
        sprite->flags &= ~SPRITE_ANIM_DONE;
    }
}
