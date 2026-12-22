#include "town/data.h"
#include "script_symbols.h"
#include "town/scene/hooks/invoke_callback_and_set_shared_pointer_second.h"
#include "town/player/state.h"

/* Installs shared buffers, clamps field +0x35C0 to at least 30, resets a counter, and updates three flags. */
void init_sbs12_scene(void) {
    GameState *activeState;
    s32 valueBeforeClamp;

    activeState = town_scene_root->town_state;
    valueBeforeClamp = activeState->snowball_best_score;
    sbs12_active_sets = &sbs12_object_set_data;
    if (valueBeforeClamp < 0x1E) {
        activeState->snowball_best_score = 0x1E;
    }
    clear_script_flag_bit(F_sbs12_pad11);
    clear_script_flag_bit(F_sbs12_pad12);
    scene_threshold_counter = 0;
    clear_script_flag_bit(F_sbs12_pad13);
}
