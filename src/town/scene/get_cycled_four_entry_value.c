#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"

#include "town/scene/choice_cycle_data.h"

/* Return the selected value from a local copy of the global table. */
#include "town/scene/milestone_rewards.h"

s32 get_cycled_four_entry_value(void) {
    SceneCycledChoiceTable table;

    table = scene_cycled_choice_values;
    return table.values[read_script_flag_range(F_sbs34_pad16, 2)];
}

/* MECHANISM: The selector operates on a stack copy of the four choice words. */
