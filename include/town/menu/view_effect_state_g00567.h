#ifndef TOWN_MENU_VIEW_EFFECT_STATE_G00567_H
#define TOWN_MENU_VIEW_EFFECT_STATE_G00567_H
/* inferred-strong view_effect_state_g00567; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A4E6C. */

#include "common.h"
#include "shared/game_work.h"
#include "shared/object_node.h"

#include "town/menu/view_state.h"
#include "sdk/libgte.h"


/* Functions defined in this translation unit. */
void spawn_flickering_triangles_from_view(FlickeringTriangleSpawner *state);
void *create_flickering_triangle(FlickeringTriangleSpawner *state_value);

extern ObjectNodeHeader flickering_triangle_spawner_node;

#endif
