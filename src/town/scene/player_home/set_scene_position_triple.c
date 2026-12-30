#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/fixed_position.h"
#include "town/scene.h"
#include "shared/town_root.h"

/* Set script variable 0, x and y of the scene position from three signed values and return y. */
s32 set_scene_position_triple(s16 *components) {
    TownResourceContext *context;

    /* BYTES: Written as variables[0] the code differs. */
    *town_scene_root->position->variables = components[0];
    context = town_scene_root;
    context->position->variables[TOWN_VAR_X] = components[1];
    return (context->position->variables[TOWN_VAR_Y] = components[2]);
}
