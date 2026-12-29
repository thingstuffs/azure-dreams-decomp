#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "town/scene/flags.h"


/* When scene_cell_dispatch_code is 2, sets scene_dispatch_mode_index to 4 and clears the current entry's state. */
void enter_mode_4_when_state_2(void) {
    if (scene_cell_dispatch_code == 2) {
        scene_dispatch_mode_index = 4;
        clear_current_progress_state();
    }
}
