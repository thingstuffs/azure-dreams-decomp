#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

extern s32 scene_captured_flags[];
extern OvWork D_000045F8;

/* Return the base value plus the unsigned-index table adjustment. */
s32 get_unsigned_indexed_adjustment(void) {
    return D_000045F8.unk_00 + D_0000414C[D_00004154[scene_captured_flags[0]]];
}
