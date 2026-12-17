#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

#include "town/devkit/work_trace_data.h"

/* Return the sum of the first entries in the two global arrays. */
s32 sum_global_array_entries(void) {
    return overlay_work_state.unk_00 + D_00004144[0];
}
