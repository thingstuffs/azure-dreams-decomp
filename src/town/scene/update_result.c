#include "common.h"
#include "town/scene/script_hooks.h"
#include "m2c_compat.h"
#include "town/scene.h"

extern s32 D_80019438;
extern M2C_UNK D_80019440;

/* Stores the mode-one total of the shared flagged entries. */
s32 compute_scene_cost_total(void) {
    return D_80019438 = sum_flagged_terminated_entries(&D_80019440, 1);
}
