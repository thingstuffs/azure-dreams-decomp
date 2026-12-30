#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"
#include "town/scene/captured_selection_data.h"

#include "town/devkit/work_trace_data.h"

/* Return the address of the second script of the current mode; the caller's script jumps to it. This build stores the
 * scripts' offsets and adds the image's base word. */
s32 get_second_script_for_mode_from_base(void) {
    return overlay_work_state.image_base +
           scene_signed_adjustment_values_b[scene_signed_adjustment_indices_b[scene_captured_mode]];
}
