#include "common.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/script_flags.h"
#include "town/player/state.h"

/* Clears the indexed flag bit unless the index is 1. */
void clear_script_flag_bit(s32 bit_index) {
    if (bit_index != snf_truth) {
        town_scene_root->event_flags[bit_index / 32] &= ~(1 << (bit_index % 32));
    }
}
