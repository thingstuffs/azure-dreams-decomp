#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "script_symbols.h"
#include "town/data.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/bowling/init_sbs12_scene.h"
#include "town/scene/counter_access.h"
#include "town/scene/script_hooks.h"

/* The snowball place (sbs12): its setup, the best score and the counter that switches a script flag.
 *
 * Inferred to be one original file, not proven: the routines stand side by side on the disc, and they use data that
 * nothing else uses. */

/* Sets up the sbs12 scene: object sets, a snowball best score of at least 30, the counter reset and F_sbs12_pad11 to
 * pad13 cleared. */
void init_sbs12_scene(void) {
    GameState *activeState;
    s32 valueBeforeClamp;

    activeState = town_scene_root->town_state;
    valueBeforeClamp = activeState->snowball_best_score;
    sbs12_active_sets = sbs12_object_set_data;
    if (valueBeforeClamp < 0x1E) {
        activeState->snowball_best_score = 0x1E;
    }
    clear_script_flag_bit(F_sbs12_pad11);
    clear_script_flag_bit(F_sbs12_pad12);
    scene_threshold_counter = 0;
    clear_script_flag_bit(F_sbs12_pad13);
}

s16 get_snowball_best_score(void) {
    return town_scene_root->town_state->snowball_best_score;
}

/*
 * Increments scene_threshold_counter and wraps 21 to nine. Sets F_sbs12_pad13 at counts eight and
 * 20 and clears it at other counts.
 */
void tick_cycling_threshold_counter(void) {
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
