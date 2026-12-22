#ifndef DUNGEON_MONSTER_WEADOG_STEER_EFFECT_TOWARD_TARGET_G00278_H
#define DUNGEON_MONSTER_WEADOG_STEER_EFFECT_TOWARD_TARGET_G00278_H
#include "engine/node/registration.h"
/* Steer effect toward target. Shared declarations. */
/* Steers and fades Weadog's effect and initializes randomly offset colored objects. */

#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/vector.h"
#include "shared/object_node.h"
#include "sdk/libc.h"
struct ObjectNodeHeader;


typedef struct SteeringEffectWork {
    s32 color; /* the packed colour word; the fade reads its red, green and blue bytes */
    /* UNION: update_weadog_steered_fading_effect writes the three color bytes of fade_color on its
     * SteeringEffectWork body and then copies the same word to draw_color. */
    union {
        struct { s8 v; } at00;
        struct { s32 v; } at00u;
        struct { u8 pad[0x1]; s8 v; } at01;
        struct { u8 pad[0x2]; s8 v; } at02;
    } fade_color;   /* overlapping accesses */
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
    /* Acceleration is selected toward the target integer halves, then added
     * to velocity before each coordinate update. The spawner seeds target
     * coordinates from its parent's position and advances this same work. */
    s32 accel_x, accel_y, accel_z;
    Fixed1616 target_x, target_y, target_z;
} SteeringEffectWork;

ObjectNodeHeader *allocate_list_node(s32 flags, ObjectNodeHeader **list_head);
s32 D_80170ED8(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void D_801712C4(SteeringEffectWork *effect, ObjectPosition *position, struct SpriteFrameState *sprite);

/* Functions defined in this file. */
void steer_effect_toward_target(SteeringEffectWork *motion, ObjectPosition *position, struct SpriteFrameState *sprite);
void update_weadog_steered_fading_effect(SteeringEffectWork *effect, ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
