/* The same code as get_mode_three_adjusted_value, but with mode 2 instead of 3. */
#include "town/devkit/state.h"
#include "town/scene/data_access.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Return the selected table value plus the global offset after mode-two calls. */
s32 get_mode_two_adjusted_value(void) {
    s32 entry_index;
    s32 entry_offset;

    entry_index = scene_captured_entry_index;
    entry_offset = scene_mode_two_entry_offsets[entry_index * 8];
    set_flag_entry_has_bit(entry_index, 2);
    print_selection_trace(2);
    return entry_offset + overlay_work_state.image_base;
}

