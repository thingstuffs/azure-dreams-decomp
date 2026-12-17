#include "common.h"
#include "town/scene/shop_entry_buffer.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"

extern s32 D_80019438;

/* Stores the mode-one total of the shared flagged entries. */
s32 compute_scene_cost_total(void) {
    return D_80019438 = sum_flagged_terminated_entries(scene_shop_item_entries, 1);
}
