#include "script_symbols.h"
#include "town/scene/service.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town/scene/cycled_scripts_data.h"

/* Return one of three script addresses, picked by the two-bit value at F_sbs34_pad16. */
s32 get_cycled_table_value(void) {
    WordBlock12 table = cycled_script_addresses;

    return table.words[read_script_flag_range(F_sbs34_pad16, 2)];
}
