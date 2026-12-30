#ifndef DUNGEON_EFFECT_RADIAL_GROUND_BURSTS_H
#define DUNGEON_EFFECT_RADIAL_GROUND_BURSTS_H
/* Radial burst shared declarations. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"


#include "dungeon/effect/sprite/directional_entries.h"

void spawn_randomized_radial_burst(ObjectPosition *origin);

#endif
