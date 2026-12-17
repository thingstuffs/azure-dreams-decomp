#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

extern OvWork overlay_work_state;

/* Return the base value plus the unsigned-index table adjustment. */
s32 get_unsigned_indexed_adjustment(void) {
    return overlay_work_state.unk_00 + D_0000414C[D_00004154[scene_captured_flags]];
}
