#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"

extern s32 D_80019438;
void add_global_step_to_state_counter(void) { town_scene_root->town_state->money += D_80019438; }
