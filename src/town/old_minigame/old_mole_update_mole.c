#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"
#include "town/data.h"
#include "town/map/variant_data.h"
#include "town/devkit/old_minigame_imports.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

#include "shared/audio_commands.h"

enum {
    MOLE_HITTABLE_Z = WORLD_UNITS(-88),
    MOLE_UP_Z = WORLD_UNITS(-112),
    MOLE_PEEP_BACK_Z = WORLD_UNITS(-40)
};

enum {
    MOLE_BASE_TICKS = 14,
    MOLE_PEEP_TICKS = 12,
    MOLE_PEEP_BACK_TICKS = 6,
    MOLE_RISE_AFTER_PEEP_TICKS = 8,
    MOLE_RESET_TICKS_LEFT = 3,
    MOLE_UP_EXTRA_TICKS = 20,
    MOLE_ESCAPE_TICKS = 8,
    MOLE_HIT_TICKS = 14,
    MOLE_HIT_SCALE_COUNT = 6
};

/* Reroll the lowest band for a short trip and the next band for a long one. */
static __inline__ s32 reroll_mole_duration(s32 roll, s32 short_limit, s32 long_limit)
{
    if (roll < short_limit) {
        return -old_minigame_rand() & 3;
    }
    if (roll < long_limit) {
        return (old_minigame_rand() % 23) + 44;
    }
    return roll;
}

/* The last tunnel leg and the escape share a direction. Only hole 3 takes a positive step. */
static __inline__ void set_mole_hole_velocity(ObjectPosition *motion, s16 hole, s32 step)
{
    if (hole & MOLE_PATH_ENDS_ALONG_X) {
        s32 x_speed = step;

        if (hole != MOLE_PATH_LEFT_HORIZONTAL) {
            x_speed = -step;
        }
        motion->velocity_x.v = x_speed;
        motion->velocity_y.v = 0;
    } else {
        motion->velocity_x.v = 0;
        motion->velocity_y.v = step;
    }
}

static __inline__ void reset_mole_sprite(SpriteFrameState *sprite)
{
    sprite->frame_entry = old_mole_frames;
    sprite->source = old_mole_sprite_source[0];
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
}

static __inline__ void start_mole_rise(MoleActorBody *mole, ObjectPosition *motion)
{
    motion->velocity_z.v = (MOLE_UP_Z - motion->z.v) / mole->ticks;
    mole->phase = MOLE_RISE;
}

/* Advance one mole by one tick as it tunnels to its hole, surfaces and takes a hit or escapes. */
void old_mole_update_mole(MoleActorBody *mole, ObjectPosition *motion, SpriteFrameState *sprite)
{
    MoleGameController *controller = mole->controller;
    u16 scale_x[MOLE_HIT_SCALE_COUNT];
    u16 scale_y[MOLE_HIT_SCALE_COUNT];
    s32 roll_or_velocity; /* BYTES: Separate roll and velocity locals compile to other code. */

    __builtin_memcpy(scale_x, old_mole_hit_scale_x_table, sizeof(scale_x));
    __builtin_memcpy(scale_y, old_mole_hit_scale_y_table, sizeof(scale_y));

    /* Move first so each leg gets its last step. Report a live mole to the round controller. */
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    mole->ticks--;
    controller->flags |= MOLE_GAME_MOLE_ALIVE;

    switch (mole->phase) {
    case MOLE_BEGIN:
        /* Spawns left set the odds of a short or long trip. The first roll is always consumed. */
        roll_or_velocity = old_minigame_rand() & 0xF;
        if (controller->spawns_left >= 25) {
            roll_or_velocity = old_minigame_rand() & 7;
        } else if (controller->spawns_left >= 19) {
            roll_or_velocity = reroll_mole_duration(roll_or_velocity, 3, 5);
        } else if (controller->spawns_left >= 7) {
            roll_or_velocity = reroll_mole_duration(roll_or_velocity, 4, 8);
        } else {
            roll_or_velocity = reroll_mole_duration(roll_or_velocity, 6, 7);
        }
        mole->ticks = roll_or_velocity + MOLE_BASE_TICKS;
        mole->duration = mole->ticks;

        /* Start along Y. The two holes on the negative X side use the mirrored sprite. */
        motion->velocity_y.v = WORLD_UNITS(-64) / mole->ticks;
        if (mole->hole < MOLE_FIRST_RIGHT_PATH) {
            sprite->flags |= SPRITE_FLIP_X;
        }
        if (mole->hole & MOLE_PATH_ENDS_ALONG_X) {
            sprite->depth_bias = -256;
            motion->velocity_y.v = -motion->velocity_y.v;
        } else {
            sprite->depth_bias = -64;
            old_minigame_select_record_entry_and_value(sprite, old_mole_vertical_frames, 0);
        }
        mole->phase = MOLE_TUNNEL_1;
        break;

    /* Allow twice the time for the longer leg along X. */
    case MOLE_TUNNEL_1:
        if (mole->ticks <= 0) {
            motion->velocity_y.v = 0;
            mole->ticks = mole->duration * 2;
            motion->velocity_x.v = WORLD_UNITS(128) / mole->ticks;
            if (mole->hole < MOLE_FIRST_RIGHT_PATH) {
                motion->velocity_x.v = -motion->velocity_x.v;
            }
            old_minigame_select_record_entry_and_value(sprite, old_mole_horizontal_frames, 0);
            mole->phase = MOLE_TUNNEL_2;
        }
        break;

    /* For the last leg, turn toward negative Y for even holes and continue along X for odd holes. */
    case MOLE_TUNNEL_2:
        if (mole->ticks <= 0) {
            mole->ticks = mole->duration;
            roll_or_velocity = WORLD_UNITS(-64) / mole->ticks;
            set_mole_hole_velocity(motion, mole->hole, roll_or_velocity);
            mole->phase = MOLE_TUNNEL_3;
        }
        break;

    case MOLE_TUNNEL_3:
        if (mole->ticks > 0) {
            break;
        }

        motion->velocity_x.v = motion->velocity_y.v = 0;
        motion->y.v -= WORLD_UNITS(4);
        reset_mole_sprite(sprite);

        /* One roll in eight gives a peep before the full rise. */
        if (old_minigame_rand() & 7) {
            mole->ticks = 16; /* BYTES: The next store overwrites this one. Both are in the original. */
            mole->ticks = mole->duration;
            start_mole_rise(mole, motion);
        } else {
            s32 peep_offset;
            s32 distance_to_surface;

            mole->ticks = MOLE_PEEP_TICKS;
            peep_offset = (old_minigame_rand() & 0xFF) << 12;
            distance_to_surface = motion->z.v - MOLE_HITTABLE_Z;
            motion->velocity_z.v = (peep_offset - distance_to_surface) / mole->ticks;
            mole->phase = MOLE_PEEP;
        }
        break;

    /* Open the hit window on the way up. Count this mole only once. */
    case MOLE_RISE:
        if (motion->z.v <= MOLE_HITTABLE_Z &&
            !(mole->flags & MOLE_CAN_BE_HIT)) {
            sprite->depth_bias = 0;
            mole->interaction_script = devkit_mole_empty_interaction_script;
            mole->flags |= MOLE_CAN_BE_HIT;
            func_8023FA58(&mole->scene, motion, old_mole_bounds);
            controller->moles_surfaced++;
        }
        if (mole->ticks == MOLE_RESET_TICKS_LEFT) {
            reset_mole_sprite(sprite);
        }
        if (mole->ticks <= 0) {
            motion->velocity_z.v = 0;
            mole->phase = MOLE_UP;
            mole->ticks = mole->duration * 2 + MOLE_UP_EXTRA_TICKS;
        }
        break;

    /* After a peep the mole ducks back down, still out of reach. */
    case MOLE_PEEP:
        if (mole->ticks <= 0) {
            mole->ticks = MOLE_PEEP_BACK_TICKS;
            motion->velocity_z.v = (MOLE_PEEP_BACK_Z - motion->z.v) / mole->ticks;
            mole->phase = MOLE_PEEP_BACK;
        }
        break;

    case MOLE_PEEP_BACK:
        if (mole->ticks <= 0) {
            mole->ticks = MOLE_RISE_AFTER_PEEP_TICKS;
            start_mole_rise(mole, motion);
        }
        break;

    /* An escape ends the streak that allows survival play. */
    case MOLE_UP:
        if (mole->ticks > 0) {
            break;
        }

        if (mole->hole & MOLE_PATH_ENDS_ALONG_X) {
            old_minigame_select_record_entry_and_value(sprite, old_mole_horizontal_frames, 0);
        } else {
            sprite->depth_bias = 64;
            old_minigame_select_record_entry_and_value(sprite, old_mole_vertical_frames, 0);
        }

        mole->flags &= ~MOLE_CAN_BE_HIT;
        controller->flags &= ~MOLE_GAME_NONE_MISSED;
        mole->ticks = MOLE_ESCAPE_TICKS;
        roll_or_velocity = WORLD_UNITS(-8);
        set_mole_hole_velocity(motion, mole->hole, roll_or_velocity);
        mole->phase = MOLE_LEAVE;
        break;

    /* Hits and escapes share the same cleanup. */
    case MOLE_LEAVE:
        if (mole->ticks <= 0) {
            old_minigame_unlink_scene_list_node(&mole->scene);
            if (mole->spawn_entry != 0) {
                mole->spawn_entry->active = 0;
            }
            func_80050D68(mole);
            {
                /* BYTES: A direct member write has the same result but compiles to other code. */
                u16 *node_flags = &NODE_HEADER(mole)->flags;
                *node_flags |= NODE_REMOVE;
            }
            scene_object_flags |= OBJECT_REMOVE_PENDING;
        }
        break;

    /* Play the hit scales from entry five down to zero before leaving. */
    case MOLE_HIT:
        if (mole->ticks == 1) {
            old_minigame_SD_Call(AUDIO_THROW);
        }
        if (mole->ticks < MOLE_HIT_SCALE_COUNT) {
            sprite->scale_x = scale_x[mole->ticks];
            sprite->scale_y = scale_y[mole->ticks];
        }
        if (mole->ticks <= 0) {
            mole->phase = MOLE_LEAVE;
        }
        break;
    }

    /* Check after the phase change so a newly surfaced mole can be hit immediately. */
    old_minigame_advance_sprite_animation_and_textures(sprite);
    if ((mole->flags & MOLE_CAN_BE_HIT) &&
        old_minigame_test_three_axis_box_overlap(old_mole_bounds, motion) != 0) {
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        mole->controller->score++; /* BYTES: controller->score compiles to other code. */
        mole->flags &= ~MOLE_CAN_BE_HIT;
        reset_mole_sprite(sprite);
        mole->ticks = MOLE_HIT_TICKS;
        mole->phase = MOLE_HIT;
    }
}
