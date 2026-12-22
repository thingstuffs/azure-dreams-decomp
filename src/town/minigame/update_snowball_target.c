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
void update_snowball_target(SnowballTargetBody *target, ObjectPosition *motion, SpriteFrameState *sprite)
{
    TownCollectionSequence *root;
    ObjectPosition *motion_source;
    PtrSet sprite_choices;
    void *next_sprite;
    PtrSet *choices_ptr;
    u16 sprite_flags_2;

    next_sprite = 0;
    root = target->sequence;
    motion_source = root->owner->position;
    sprite_choices = snowball_target_launch_animations;
    advance_sprite_animation_and_textures(sprite);
    add_motion_deltas_to_position(motion);
    choices_ptr = &sprite_choices;

    switch (target->mode) {
    case 0:
        sprite->color.word += 0x101010;
        if ((u8)sprite->color.word < 0xa0) {
            break;
        }
        sprite->color.word = 0x808080;
        sprite_flags_2 = sprite->flags;

        sprite_flags_2 &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

        sprite->flags = sprite_flags_2;
        target->mode++;
        break;

    case 1:
        if (target->flags & 1) {
            next_sprite = choices_ptr->ptr[rand() % 3];
            motion->velocity_x.v = ((rand() & 0x7f) - 0x40) << 15;
            motion->velocity_z.v = (0 - ((rand() & 0xf) + 8)) << 16;
            if (motion->velocity_x.v > 0) {
                sprite->flags |= SPRITE_FLIP_X;
            }
            motion->velocity_y.v = motion_source->velocity_y.v;
            target->mode = 0x20;
        }
        if (root->state != 10) {
            break;
        }
        if (rand() & 1) {
            next_sprite = snowball_target_finish_frames_a;
        } else {
            next_sprite = snowball_target_finish_frames_b;
        }
        target->mode = 0x100;
        break;

    case 0x20:
    {
        s32 floor_y;

        motion->velocity_z.v += 0x40000;
        floor_y = (s16)query_lowered_transform_position(motion);
        if (floor_y < motion->z.v) {
            motion->z.v = floor_y;
            motion->velocity_z.v = (-motion->velocity_z.v) >> 3;
        }
        if (sprite->flags & SPRITE_ANIM_DONE) {
            target->timer = 10;
            if (sprite->frame_entry == snowball_target_terminal_hit_frames) {
                sprite->color.word = 0xa0a0a0;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                target->mode = 0x22;
                break;
            }
            if (rand() & 1) {
                next_sprite = snowball_target_rebound_frames_a;
            } else {
                next_sprite = snowball_target_rebound_frames_b;
            }
            target->mode++;
        }
        motion->velocity_x.v -= motion->velocity_x.v >> 3;
        motion->velocity_y.v -= motion->velocity_y.v >> 3;
        break;
    }

    case 0x21:
    {
        s32 floor_y;
        u16 sprite_flags;

        motion->velocity_z.v += 0x40000;
        floor_y = (s16)query_lowered_transform_position(motion);
        if (floor_y < motion->z.v) {
            motion->z.v = floor_y;
            motion->velocity_z.v = (-motion->velocity_z.v) >> 3;
        }
        motion->velocity_x.v -= motion->velocity_x.v >> 3;
        motion->velocity_y.v -= motion->velocity_y.v >> 3;
        sprite_flags = sprite->flags;
        if (!(sprite_flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        sprite->color.word = 0xa0a0a0;
        target->mode++;
        break;
    }

    case 0x22:
        sprite->color.word += (s32)0xffdfdfe0;
        if (motion->z.v > 0) {
            motion->velocity_z.v = 0;
            motion->z.v = 0;
        }
        if ((u8)sprite->color.word < 0x20) {
            sprite->color.word = 0;
        }
        if (root->state != 9) {
            target->timer--;
            if (target->timer > 0) {
                break;
            }
        }
        target->mode = 0xfff;
        break;

    case 0x100:
        sprite->color.word = 0xa0a0a0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        target->mode++;
                        /* fallthrough */
    case 0x101:
        sprite->color.word += (s32)0xffdfdfe0;
        if ((u8)sprite->color.word < 0x20) {
            sprite->color.word = 0;
            target->mode = 0xfff;
        }
        break;

    case 0xfff:
        NODE_MARK_REMOVE(target);
        break;

    }

    if (next_sprite != 0) {
        select_record_entry_and_value(sprite, next_sprite, 0);
        sprite->flags &= ~SPRITE_ANIM_DONE;
    }
}
