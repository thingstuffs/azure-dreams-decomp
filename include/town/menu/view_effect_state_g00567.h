#ifndef TOWN_MENU_VIEW_EFFECT_STATE_G00567_H
#define TOWN_MENU_VIEW_EFFECT_STATE_G00567_H

#include "common.h"
#include "shared/game_work.h"
#include "shared/object_node.h"

#include "town/menu/view_state.h"
#include "sdk/libgte.h"


/* Functions defined in this file. */
void spawn_flickering_triangles_from_view(FlickeringTriangleSpawner *spawner);
void *create_flickering_triangle(FlickeringTriangleSpawner *state_value);

extern ObjectNodeHeader flickering_triangle_spawner_node;

#endif
