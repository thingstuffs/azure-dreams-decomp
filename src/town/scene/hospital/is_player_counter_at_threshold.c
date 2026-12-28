#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Returns 1 when script variable 3 is from -64 to -1. */
s32 is_script_var_3_from_minus_64_to_minus_1(void)
{
    return town_scene_root->position->script_var_3 >= -64U;
}
