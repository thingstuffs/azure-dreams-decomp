#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"
#include "town/devkit/work_trace_data.h"

/* Run the indexed operation and return the base plus its table value. */
s32 run_indexed_operation_plus_base(s32 table_index, s32 call_input, s32 call_param) {
    dispatch_entry_flags_a0700244(table_index);
    return devkit_kseg1_overlay_work_record.unk_00 + devkit_indexed_operation_offsets[table_index];
}

