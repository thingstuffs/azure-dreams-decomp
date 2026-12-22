#ifndef TOWN_PLAYER_RADIAL_OFFSET_EFFECTS_G00543_H
#define TOWN_PLAYER_RADIAL_OFFSET_EFFECTS_G00543_H
/* Create randomized radial offset effects. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
#include "town/map/radial_motion_effect_g00586.h"


struct Dst;

struct Elem;

extern s32 town_radial_offset_callback;
#include "town/data.h"

/* Functions defined in this file. */
ObjectNodeHeader *create_randomized_offset_effect(ReverseMotionSource *source, u32 angle);

#endif
