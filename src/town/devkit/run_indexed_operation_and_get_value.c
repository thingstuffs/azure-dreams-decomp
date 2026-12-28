#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"
#include "town/data.h"

/* Run the indexed operation and return its table value. */
s32 propagate_shop_flag_pair_and_get_dispatch_value(s32 table_index) {
    propagate_indexed_flag_pair(table_index);
    return devkit_entry_dispatch_values[table_index];
}
