#ifndef TOWN_PLAYER_RADIAL_OFFSET_EFFECTS_G00543_H
#define TOWN_PLAYER_RADIAL_OFFSET_EFFECTS_G00543_H
/* Create randomized radial offset effects. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8009A1CC. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_payload.h"
#include "engine/node.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "town/map/radial_motion_effect_g00586.h"

#ifndef NULL
#define NULL 0
#endif

struct Dst;

struct Elem;

/* arg0 in spawn_radial_objects */
typedef struct S_80097AD0_1 {
    s32 unk_00;
    s32 unk_04;
    s32 unk_08;
} S_80097AD0_1;

/* arg1 in spawn_radial_objects */
/* object in spawn_radial_objects */

extern s32 town_radial_offset_callback;
#include "town/data.h"


/* Functions defined in this translation unit. */
void *create_randomized_offset_effect(ReverseMotionSource *source, u32 angle);
void spawn_radial_objects(struct ObjectPosition *origin, S_80097AD0_1 *spread, s32 count);

#endif
