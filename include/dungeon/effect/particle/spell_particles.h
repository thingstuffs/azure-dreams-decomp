#ifndef DUNGEON_EFFECT_PARTICLE_SPELL_PARTICLES_H
#define DUNGEON_EFFECT_PARTICLE_SPELL_PARTICLES_H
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


#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "shared/position_views.h"
#include "dungeon/effect/depth_projection_work.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
struct ObjectNodeHeader;














void advance_damped_motion_and_fade_effect(DampedFadeBody *,ObjectPosition *);




#endif
