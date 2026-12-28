#ifndef MODULE_DUNGEON_OVL_BE1084_H
#define MODULE_DUNGEON_OVL_BE1084_H
#include "shared/gpu_packets.h"
#include "dungeon/monster/death.h"
#include "common.h"
#include "shared/fade_effect.h"
#include "shared/game_work.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "sdk/rand.h"


/* Project linked points and queue their tile and draw-mode packets for rendering. */
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "shared/position_views.h"
#include "dungeon/effect/depth_projection_work.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
struct ObjectNodeHeader;

/* Advance the effect motion, fade its color, and flag it near its target or when faded out. */
/* Advance and damp motion; scale the current color by the remaining lifetime. */














/* Update the effect's transform, color, and depth, and flag it when its lifetime expires. */

void advance_damped_motion_and_fade_effect(DampedFadeBody *,ObjectPosition *);




#endif
