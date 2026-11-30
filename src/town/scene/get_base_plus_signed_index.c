/* Relinked copy of town/func_808B82AC (func_808B82AC.c); retail differs only at relocation sites. */
#include "town/scene/selection_adjustments.h"
#include "common.h"
#include "town/scene.h"
#include "town/devkit.h"

extern s32 scene_captured_flags[];
extern OvWork D_000045F8;

/* Return the base value plus the signed-index table adjustment. */
s32 get_base_plus_signed_index(void) {
    return D_000045F8.unk_00 + D_00004124[D_00004130[scene_captured_flags[0]]];
}
