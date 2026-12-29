#include "town/devkit/state.h"
#include "town/scene/data_access.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Check entry 2 for the step flag, trace kind 2 and return the image base plus the selected row's offset. */
s32 get_mode_two_adjusted_value(void) {
    s32 entry_index;
    s32 entry_offset;

    entry_index = scene_captured_entry_index;
    entry_offset = scene_mode_two_entry_offsets[entry_index * 8];
    set_flag_entry_has_bit(entry_index, 2);
    print_selection_trace(2);
    return entry_offset + overlay_work_state.image_base;
}

