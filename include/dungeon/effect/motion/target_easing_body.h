#ifndef DUNGEON_EFFECT_MOTION_TARGET_EASING_BODY_H
#define DUNGEON_EFFECT_MOTION_TARGET_EASING_BODY_H

#include "common.h"

/* Body of a child effect eased toward a moving target: update_directional_actor_effect fills it and installs
 * move_effect_toward_target, which advances the 16.16 target by the velocity while ticks_left is positive and
 * moves the node a fifth of the way toward it each frame. */
typedef struct TargetEasingEffectBody {
    /* 0x00 */ void *owner; /* the parent directional effect */
    /* 0x04 */ u8 pad_04[0x2];
    /* 0x06 */ s16 unk_06;
    /* 0x08 */ u8 pad_08[0x2];
    /* 0x0A */ s16 unk_0A;
    /* 0x0C */ u8 pad_0C[0x10];
    /* 0x1C */ s32 target_x;
    /* 0x20 */ s32 target_y;
    /* 0x24 */ s32 target_z;
    /* 0x28 */ u8 pad_28[0xC];
    /* 0x34 */ s32 vel_x;
    /* 0x38 */ s32 vel_y;
    /* 0x3C */ s32 vel_z;
    /* 0x40 */ u8 pad_40[0x8];
    /* 0x48 */ u16 ticks_left;
} TargetEasingEffectBody;

/* Body of the moving trail child: its callback's target/velocity record, whose first word is the parent
 * effect, and the phase after it (the impact child keeps its phase at the same offset). */
typedef struct DirectionalTrailBody {
    TargetEasingEffectBody motion;
    s16 state;
} DirectionalTrailBody;

#endif
