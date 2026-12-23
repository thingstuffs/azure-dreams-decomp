#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"


/* Check whether the low six input bits match the town state value. */
s32 match_input_low_bits_to_state(TownInput *input)
{
    GameState *state = town_scene_root->town_state;
    s32 value = input->value;

    value &= 0x3F;
    return state->town_progress[0].progress.value == value;
}
