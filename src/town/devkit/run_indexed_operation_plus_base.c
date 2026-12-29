#include "common.h"
#include "town/scene/flags.h"
#include "town/devkit.h"
#include "town/devkit/work_trace_data.h"

/* Settles the flag pair at this index (propagate_indexed_flag_pair) and returns the overlay base plus the offset at
 * this index. */
s32 propagate_shop_flag_pair_and_get_based_offset(s32 table_index) {
    propagate_indexed_flag_pair(table_index);
    return devkit_kseg1_overlay_work_record.image_base + devkit_indexed_operation_offsets[table_index];
}

