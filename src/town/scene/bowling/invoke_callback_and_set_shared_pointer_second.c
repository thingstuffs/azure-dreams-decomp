#include "town/data.h"
#include "script_symbols.h"
#include "town/scene/hooks/invoke_callback_and_set_shared_pointer_second.h"
#include "town/player/state.h"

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
