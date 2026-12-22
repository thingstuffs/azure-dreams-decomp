#ifndef TOWN_MAP_RADIAL_MOTION_EFFECT_G00586_H
#define TOWN_MAP_RADIAL_MOTION_EFFECT_G00586_H
/* Radial motion effect shared declarations. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"

/* The two radial spawners fill the same coordinate and launch velocity fields. */
typedef struct ReverseMotionSource {
    s16 unk0;
    s16 x;
    s16 unk4;
    s16 z;
    s16 unk8;
    u16 y;
    s32 velocity_x;
    s32 velocity_y;
    s16 unk14;
    s16 field16;
} ReverseMotionSource;





#include "town/map/motion.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

/* Functions defined in this file. */
ObjectNodeHeader *create_reverse_motion_effect(ReverseMotionSource *source_motion, u32 flags);

#endif
