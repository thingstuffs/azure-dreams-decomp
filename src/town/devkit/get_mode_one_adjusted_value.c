#include "town/devkit/state.h"
#include "town/scene/data_access.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Use the selected row's offset in mode zero or the fallback address otherwise. Check entry 1 for the step flag and
 * add the image base. */
s32 get_mode_one_adjusted_value(void) {
    s32 entry_offset;

    if (scene_captured_mode == SCENE_LIST_BY_ROW) {
        entry_offset = scene_mode_one_entry_offsets[scene_captured_entry_index * 8];
    } else {
        entry_offset = (s32)&scene_mode_one_fallback_target[0];
    }
    set_flag_entry_has_bit(scene_captured_entry_index, 1);
    return entry_offset + overlay_work_state.image_base;
}
