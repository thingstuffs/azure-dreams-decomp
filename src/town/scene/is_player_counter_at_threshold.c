#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* True when the third script variable has reached the -64 threshold. */
s32 is_player_counter_at_threshold(void)
{
    return town_scene_root->position->script_var_3 >= -64U;
}
