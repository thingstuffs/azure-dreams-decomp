#include "common.h"
#include "town/minigame/snowball.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "town/scene/collection.h"
#include "shared/object_flags.h"
#include "town/person/position.h"
#include "sdk/libc.h"
#include "slus.h"
#include "town/minigame.h"
#include "town/player/position.h"

/* Updates a sprite's launch, bounce, and fade states. */
void update_snowball_target(SnowballTargetBody *target, ObjectPosition *position, SpriteFrameState *sprite) {
    void *next_frames = NULL;
    TownCollectionSequence *root = target->sequence;
    ObjectPosition *actor_motion = root->actor_node->position;
    void *hit_frame_choices[SNOWBALL_LAUNCH_CHOICES] = {
        snowball_target_finish_frames_a, snowball_target_finish_frames_b, snowball_target_terminal_hit_frames
    };
    u16 sprite_flags_2;

    advance_sprite_animation_and_textures(sprite);
    add_motion_deltas_to_position(position);

    switch (target->target_state) {
    case SNOWBALL_TARGET_APPEARS:
        sprite->color.word += 0x101010;
        if ((u8)sprite->color.word < 0xa0) {
            break;
        }
        sprite->color.word = COLOR_NEUTRAL;
        sprite_flags_2 = sprite->flags;

        sprite_flags_2 &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

        sprite->flags = sprite_flags_2;
        target->target_state++;
        break;

    case SNOWBALL_TARGET_STANDS:
        if (target->flags & SNOWBALL_TARGET_STRUCK) {
            next_frames = hit_frame_choices[rand() % SNOWBALL_LAUNCH_CHOICES];
            position->velocity_x.v = ((rand() & 0x7f) - 0x40) << 15;
            position->velocity_z.v = (0 - ((rand() & 0xf) + 8)) << 16;
            if (position->velocity_x.v > 0) {
                sprite->flags |= SPRITE_FLIP_X;
            }
            position->velocity_y.v = actor_motion->velocity_y.v;
            target->target_state = SNOWBALL_TARGET_HIT;
        }
        if (root->state != SNOWBALL_NEXT_ROUND) {
            break;
        }
        if (rand() & 1) {
            next_frames = snowball_target_finish_frames_a;
        } else {
            next_frames = snowball_target_finish_frames_b;
        }
        target->target_state = SNOWBALL_TARGET_LEAVES;
        break;

    case SNOWBALL_TARGET_HIT: {
        s32 ground_height;

        position->velocity_z.v += WORLD_UNITS(4);
        ground_height = query_ground_height(position);
        if (ground_height < position->z.v) {
            position->z.v = ground_height;
            position->velocity_z.v = (-position->velocity_z.v) >> 3;
        }
        if (sprite->flags & SPRITE_ANIM_DONE) {
            target->hit_fade_ticks = 10;
            if (sprite->frame_entry == snowball_target_terminal_hit_frames) {
                sprite->color.word = SNOWBALL_TARGET_FADE_COLOR;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                target->target_state = SNOWBALL_TARGET_HIT_FADES;
                break;
            }
            if (rand() & 1) {
                next_frames = snowball_target_rebound_frames_a;
            } else {
                next_frames = snowball_target_rebound_frames_b;
            }
            target->target_state++;
        }
        position->velocity_x.v -= position->velocity_x.v >> 3;
        position->velocity_y.v -= position->velocity_y.v >> 3;
        break;
    }

    case SNOWBALL_TARGET_REBOUND: {
        s32 ground_height;
        u16 sprite_flags;

        position->velocity_z.v += WORLD_UNITS(4);
        ground_height = query_ground_height(position);
        if (ground_height < position->z.v) {
            position->z.v = ground_height;
            position->velocity_z.v = (-position->velocity_z.v) >> 3;
        }
        position->velocity_x.v -= position->velocity_x.v >> 3;
        position->velocity_y.v -= position->velocity_y.v >> 3;
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite->color.word = SNOWBALL_TARGET_FADE_COLOR;
        target->target_state++;
        break;
    }

    case SNOWBALL_TARGET_HIT_FADES:
        sprite->color.word += 0xffdfdfe0;
        if (position->z.v > 0) {
            position->velocity_z.v = 0;
            position->z.v = 0;
        }
        if ((u8)sprite->color.word < 0x20) {
            sprite->color.word = 0;
        }
        if (root->state != SNOWBALL_ROLLED) {
            target->hit_fade_ticks--;
            if (target->hit_fade_ticks > 0) {
                break;
            }
        }
        target->target_state = SNOWBALL_TARGET_REMOVED;
        break;

    case SNOWBALL_TARGET_LEAVES:
        sprite->color.word = SNOWBALL_TARGET_FADE_COLOR;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        target->target_state++;
                        /* fallthrough */
    case SNOWBALL_TARGET_FADES:
        sprite->color.word += 0xffdfdfe0;
        if ((u8)sprite->color.word < 0x20) {
            sprite->color.word = 0;
            target->target_state = SNOWBALL_TARGET_REMOVED;
        }
        break;

    case SNOWBALL_TARGET_REMOVED:
        NODE_MARK_REMOVE(target);
        break;
    }

    if (next_frames != NULL) {
        select_record_entry_and_value(sprite, next_frames, 0);
        sprite->flags &= ~SPRITE_ANIM_DONE;
    }
}
