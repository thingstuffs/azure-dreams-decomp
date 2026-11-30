#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

extern OvWork D_000045F8;

/* Return the sum of the first entries in the two global arrays. */
s32 sum_global_array_entries(void) {
    return D_000045F8.unk_00 + D_00004144[0];
}
