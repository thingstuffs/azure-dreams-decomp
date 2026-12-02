#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

extern OvWork ov_work;

/* Return the sum of the first entries in the two global arrays. */
s32 sum_global_array_entries(void) {
    return ov_work.unk_00 + D_00004144[0];
}
