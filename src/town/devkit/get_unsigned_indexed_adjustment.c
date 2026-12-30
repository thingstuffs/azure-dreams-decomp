#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Return the base value plus the unsigned-index table adjustment. */
s32 get_unsigned_indexed_adjustment(void) {
    return overlay_work_state.image_base +
           scene_unsigned_adjustment_values[scene_unsigned_adjustment_indices[scene_captured_mode]];
}
