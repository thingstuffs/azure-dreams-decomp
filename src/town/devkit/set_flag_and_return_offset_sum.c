#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/devkit/work_trace_data.h"

/* Call set_indexed_flag and return the base value plus its adjustment. */
s32 set_flag_and_return_offset_sum(void) {
    s32 base_value;
    s32 adjustment;

    set_indexed_flag(DEVKIT_SPECIAL_VALUE_READ);
    base_value = overlay_work_state.image_base;
    adjustment = scene_work_state_fixed_offset_b[0];
    return base_value + adjustment;
}
