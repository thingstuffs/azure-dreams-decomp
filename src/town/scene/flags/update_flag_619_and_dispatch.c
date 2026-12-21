#include "town/scene/entry_flag_queries.h"
#include "script_symbols.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene/flags.h"
#include "shared/town_root.h"
#include "town/player/state.h"

#include "shared/object_node.h"
#include "town/scene/pool_scene_data.h"

/* Conditionally updates flag 0x619, then dispatches D_800190C0 to the callback. */
void change_map_after_flag_test(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    if (get_script_flag_mask(Fp_bibian_pool) != 0) {
        clear_script_flag_bit(F_sbs13_pad32);
    }
    town_scene_root->services->change_map(&pool_map_change_destination);
}

/* MECHANISM: The call-shaped body naturally gives the 0x18 frame with only ra saved.
   The direct pointer/vtable load chain preserves the two dependent load-delay nops.
   Town's 2.7.2-cdk-G0 schedule places the page base and indirect-call argument exactly. */
