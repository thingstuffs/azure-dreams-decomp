#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

#include "town/devkit/work_trace_data.h"

/* Return the overlay image base plus the first fixed offset in table A. */
s32 sum_work_state_and_first_offset(void) {
    return overlay_work_state.image_base + scene_work_state_fixed_offset_a[0];
}
