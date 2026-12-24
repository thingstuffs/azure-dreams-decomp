#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"
#include "town/data.h"

/* Run the indexed operation and return its table value. */
s32 run_indexed_operation_and_get_value(s32 table_index, s32 call_input, s32 call_param, s32 call_extra) {
    propagate_indexed_flag_pair(table_index);
    return devkit_entry_dispatch_values[table_index];
}
