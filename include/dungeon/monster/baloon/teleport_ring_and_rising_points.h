#include "engine/node/allocation.h"
#ifndef DUNGEON_MONSTER_BALOON_TELEPORT_RING_AND_RISING_POINTS_H
#define DUNGEON_MONSTER_BALOON_TELEPORT_RING_AND_RISING_POINTS_H
/* Update the radial segments and create the rising points that segment zero emits with 15 ticks left. */

#include "common.h"
#include "dungeon/effect/radial_effect_segment.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_flags.h"
#include "engine/node.h"

#include "shared/sprite_frame_state.h"

void create_offset_sprite_effect(ObjectNodeHeader *parent, s32 color, s16 x_offset, s16 y_offset, s32 z_offset,
                                 s32 motion_scale);
void update_radial_effect_segment(RadialEffectSegmentBody *effect, ObjectPosition *position);

#endif
