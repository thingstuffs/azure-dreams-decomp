#include "script_symbols.h"
#include "town/scene/map_selection_data.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "sdk/memory.h"
#include "town/scene/dialogue.h"

/* Returns one of four table values picked by the choice at Ftt_pad61, first moving to the next one unless Ftt_pad128
 * is set. */
s32 cycle_selection_unless_flag(void) {
    s32 table[4];
    s32 selection;

    memcpy(table, town_map_cycled_selection_values, sizeof(table));
    selection = read_script_flag_range(Ftt_pad61, 2);
    if (get_script_flag_mask(Ftt_pad128) == 0) {
        selection++;
        if (selection == 4) {
            selection = 0;
        }
        write_script_flag_range(Ftt_pad61, selection, 2);
    }
    return table[selection];
}
