#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"

/* Set dispatch mode 2. Set the current progress state to 3 for dispatch code 3 and to 1 otherwise. */
void set_dispatch_mode_two(void) {
    scene_dispatch_mode_index = 2;
    if (3 == scene_cell_dispatch_code) {
        set_selected_entry_state_3();
        return;
    }
    set_current_progress_state();
}
