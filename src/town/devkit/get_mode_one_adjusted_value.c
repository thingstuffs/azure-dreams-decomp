#include "town/devkit/state.h"
#include "town/scene/data_access.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Picks the selected table value (or a fixed table's address) and returns it plus the global offset after a mode-one call. */
s32 get_mode_one_adjusted_value(void) {
    s32 held;

    if (scene_captured_mode == 0) {
        held = scene_mode_one_entry_offsets[scene_captured_entry_index * 8];
    } else {
        held = (s32)&scene_mode_one_fallback_target[0];
    }
    set_flag_entry_has_bit(scene_captured_entry_index, 1);
    return held + overlay_work_state.image_base;
}
