#ifndef TOWN_PLAYER_EFFECT_ORBIT_AND_SPINNING_MESHES_H
#define TOWN_PLAYER_EFFECT_ORBIT_AND_SPINNING_MESHES_H
struct ObjectPosition;

#include "common.h"
#include "town/event/mesh_motion.h"
#include "town/event/motion_step_data.h"
#include "town/event/saved_motion_data.h"
#include "shared/vector.h"
#include "shared/entity.h"
#include "sdk/libgte.h"
#include "town/player/effect/colored_line_mesh_rendering.h"

extern MeshQuadRecord town_event_half_scale_mesh;
extern MeshQuadRecord town_event_full_scale_mesh;


extern Fixed1616 town_motion_offset_position[3];
extern Fixed1616 town_motion_orbit_angle; /* rotation of the orbit; the integer half is the angle */

#include "town/menu/line_effects.h"


#endif
