#ifndef TOWN_SCENE_COMMON_EFFECT_RANDOM_RADIAL_SPRITE_EFFECTS_H
#define TOWN_SCENE_COMMON_EFFECT_RANDOM_RADIAL_SPRITE_EFFECTS_H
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
#include "town/map/effect/radial_fading_particles.h"


#include "town/data.h"

ObjectNodeHeader *create_randomized_offset_effect(ObjectPosition *source, u32 angle);

#endif
