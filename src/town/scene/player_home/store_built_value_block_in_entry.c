#include "script_symbols.h"
#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/player_home/spawn_lists_and_rank_offsets.h"
#include "town/scene.h"
#include "town/player/state.h"



/* Gives the row the two built spawn entries, clears F_sbs01_pad13 and returns 0. */
s32 store_built_value_block_in_entry(SceneObjectSet *set, s32 entry_index) {
    set->choices.rows[entry_index].spawn_entries = build_two_home_spawn_offsets();
    clear_script_flag_bit(F_sbs01_pad13);
    return 0;
}
