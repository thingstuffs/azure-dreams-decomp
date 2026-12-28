#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/fixed_position.h"
#include "town/scene.h"
#include "shared/town_root.h"


/* Set the scene position record's script_var_0, x and y from three signed values and return y. */
s32 set_scene_position_triple(s16 *components) {
    TownResourceContext *context;

    {
        s32 *first = &town_scene_root->position->script_var_0;
        *first = components[0];
    }
    context = town_scene_root;
    context->position->x = components[1];
    return (context->position->y = components[2]);
}
