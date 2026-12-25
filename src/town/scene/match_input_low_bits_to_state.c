#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Check whether the group of the object set equals the town state value. */
s32 match_input_low_bits_to_state(TownObjectSet *set)
{
    GameState *state = town_scene_root->town_state;
    s32 group = (set->flags >> 24) & 0x3F;

    return state->town_progress[0].progress.value == group;
}
