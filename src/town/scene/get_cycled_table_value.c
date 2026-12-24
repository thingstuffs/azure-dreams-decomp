#include "script_symbols.h"
#include "town/scene/service.h"
#include "common.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "shared/word_blocks.h"

extern WordBlock12 cycled_script_addresses;

/* Select a value from the table using the result of query 0x990. */
s32 get_cycled_table_value(void) {
    WordBlock12 table = cycled_script_addresses;

    return table.words[read_script_flag_range(F_sbs34_pad16, 2)];
}
