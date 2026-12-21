#include "script_symbols.h"
#include "town/scene/script_hooks.h"
#include "town/data.h"
#include "town/player/state.h"

/*
 * Increments scene_threshold_counter and wraps 21 to nine. Sets F_sbs12_pad13 at counts eight and
 * 20 and clears it at other counts.
 */
void tick_cycling_threshold_counter(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    scene_threshold_counter++;
    if (scene_threshold_counter >= 21) {
        scene_threshold_counter = 9;
    }
    if (scene_threshold_counter == 8 || scene_threshold_counter == 20) {
        set_script_flag_bit(F_sbs12_pad13);
    } else {
        clear_script_flag_bit(F_sbs12_pad13);
    }
}
