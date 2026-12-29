#include "town/scene/entry_flag_queries.h"
#include "script_symbols.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene/flags.h"
#include "shared/town_root.h"
#include "town/player/state.h"

#include "shared/object_node.h"
#include "town/scene/pool_scene_data.h"

/* Clears F_sbs13_pad32 if Fp_bibian_pool is set, then changes to the pool map. */
void change_map_to_pool(void) {
    if (get_script_flag_mask(Fp_bibian_pool) != 0) {
        clear_script_flag_bit(F_sbs13_pad32);
    }
    town_scene_root->services->change_map(&pool_map_change_destination);
}

