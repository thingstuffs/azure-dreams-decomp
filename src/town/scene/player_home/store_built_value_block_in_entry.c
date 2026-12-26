#include "script_symbols.h"
#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/build_selected_entry_output_g01237.h"
#include "town/scene.h"
#include "town/player/state.h"



/* Store the data block in the indexed entry and invoke func_8001E5F0 for 0x402. */
s32 store_built_value_block_in_entry(SceneObjectSet *set, s32 entry_index) {
    set->choices.rows[entry_index].value = build_two_record_value_block();
    clear_script_flag_bit(F_sbs01_pad13);
    return 0;
}
