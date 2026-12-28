#ifndef DUNGEON_MONSTER_WEADOG_STEER_EFFECT_TOWARD_TARGET_G00278_H
#define DUNGEON_MONSTER_WEADOG_STEER_EFFECT_TOWARD_TARGET_G00278_H
#include "engine/node/registration.h"
/* Steer effect toward target. Shared declarations. */
/* Steers and fades Weadog's effect and initializes randomly offset colored objects. */

#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
#include "engine/node/allocation.h"
struct ObjectNodeHeader;


typedef struct SteeringEffectWork {
    s32 color; /* the packed colour word; the fade reads its red, green and blue bytes */
    SpriteColor fade_color; /* the faded colour; the fourth byte is not written */
    s32 draw_color;
    u8 pad_0C[8];
    s16 param_14;
    u8 pad_16;
    u8 state;
    u8 pad_18[0x1A];
    s16 timer;
    s16 fade_length;
    s16 origin_x, origin_y, origin_z;
    u8 pad_3C[4];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    /* Each steering step moves by the velocity, adds this acceleration to it, clamps it and then picks a new
     * acceleration toward the integer halves of the target. The spawner seeds target coordinates from its parent's
     * position and advances this same work. */
    s32 accel_x, accel_y, accel_z;
    Fixed1616 target_x, target_y, target_z;
} SteeringEffectWork;


void steer_effect_toward_target(SteeringEffectWork *motion, ObjectPosition *position, struct SpriteFrameState *sprite);
void update_weadog_steered_fading_effect(SteeringEffectWork *effect, ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
