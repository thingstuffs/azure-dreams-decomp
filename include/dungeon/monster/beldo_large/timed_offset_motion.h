#ifndef DUNGEON_MONSTER_BELDO_LARGE_TIMED_OFFSET_MOTION_H
#define DUNGEON_MONSTER_BELDO_LARGE_TIMED_OFFSET_MOTION_H

#include "common.h"
#include "shared/sprite_part_command.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Body of the timed offset motion particle: create_timed_offset_motion_effect fills it and installs
 * advance_beldo_large_particle, which moves the particle toward the target until it arrives or the timer ends. */
typedef struct TimedOffsetMotionBody {
    u8 pad_00[0x18];
    s16 timer; /* 0x18 */
    s16 pad_1A;
    s16 target_x; /* 0x1C */
    s16 target_y; /* 0x1E */
    s16 target_z; /* 0x20 */
    u8 pad_22[6];
    SpritePartCommand sprite_commands[1]; /* 0x28 */
    u8 pad_34[0x28];
    s32 velocity_x; /* 0x5C */
    s32 velocity_y; /* 0x60 */
    s32 velocity_z; /* 0x64 */
    s32 acceleration_x; /* 0x68 */
    s32 acceleration_y; /* 0x6C */
    s32 acceleration_z; /* 0x70 */
} TimedOffsetMotionBody;

void advance_beldo_large_particle(TimedOffsetMotionBody *obj, ObjectPosition *pos, SpriteFrameState *sprite);

#endif
