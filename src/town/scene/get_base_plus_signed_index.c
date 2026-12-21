/* Relinked copy of town/func_808B82AC (func_808B82AC.c); retail differs only at relocation sites. */
#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Return the base value plus the signed-index table adjustment. */
s32 get_base_plus_signed_index(void) {
    return overlay_work_state.unk_00 + scene_signed_adjustment_values_b[scene_signed_adjustment_indices_b[scene_captured_flags]];
}
