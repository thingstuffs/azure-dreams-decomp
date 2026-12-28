#include "common.h"
#include "town/scene/flags.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/data.h"

/* Call clear_total_progress_state when the current check returns zero, then return one. */
s32 clear_total_progress_state_unless_gated(void) {
    if (get_script_flag_mask(scene_gate_script_flag) == 0) {
        clear_total_progress_state();
    }
    return 1;
}
