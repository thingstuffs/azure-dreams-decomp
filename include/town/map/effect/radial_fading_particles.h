#ifndef TOWN_MAP_EFFECT_RADIAL_FADING_PARTICLES_H
#define TOWN_MAP_EFFECT_RADIAL_FADING_PARTICLES_H
/* Radial motion effect shared declarations. */

#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node.h"

#include "town/map/motion.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

ObjectNodeHeader *create_reverse_motion_effect(ObjectPosition *source_motion, u32 angle);

#endif
