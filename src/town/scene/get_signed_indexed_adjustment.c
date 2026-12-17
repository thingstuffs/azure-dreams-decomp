#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Return the base value plus the signed-index table adjustment. */
s32 get_signed_indexed_adjustment(void) {
    return overlay_work_state.unk_00 + D_00004114[D_00004120[scene_captured_flags]];
}
