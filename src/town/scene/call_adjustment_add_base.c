#include "town/shop/state.h"
#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

#include "town/devkit/work_trace_data.h"

/* Call func_80003BCC and return the base value plus its adjustment. */
s32 call_adjustment_and_add_base(void) {
    s32 base_value;
    s32 adjustment;
    s32 result;

    func_80003BCC(0x20C);
    base_value = overlay_work_state.unk_00;
    adjustment = scene_work_state_fixed_offset_b[0];
    result = base_value + adjustment;
    return result;
}
