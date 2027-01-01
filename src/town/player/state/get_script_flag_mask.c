#include "common.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/player/state.h"

/* Returns the indexed flag mask, with indices 0 and 1 yielding constant false and true. */
s32 get_script_flag_mask(s32 flagIndex) {
    s32 result;

    if (flagIndex != snf_false) {
        if (flagIndex != snf_truth) {
            result = town_scene_root->event_flags[flagIndex / 32] & (1 << (flagIndex % 32));
        } else {
            result = 1;
        }
    } else {
        result = 0;
    }
    return result;
}
