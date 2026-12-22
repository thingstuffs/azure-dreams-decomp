#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"
#include "shared/vector.h"

/* The first access through the root slot preserves the reload before y. */
typedef struct S_func_8001A854_0 {
    TownResourceContext *root;
} S_func_8001A854_0;

/* Calls the state handler and copies two state values to the output. */
void fetch_scene_position_xy(SignedPair16 *output, s32 handler_arg) {
    town_scene_root->services->callback_258(handler_arg);
    output->x = ((S_func_8001A854_0 *)&town_scene_root)->root->position->x;
    output->y = town_scene_root->position->y;
}
