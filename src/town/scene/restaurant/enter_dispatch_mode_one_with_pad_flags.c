#include "script_symbols.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"
#include "town/player/state.h"

/* Set dispatch mode 1 and flag F_sbs14_pad14, then call set_selected_entry_state_3. */
void set_mode_one_pad14_and_entry_state_three(void) {
    scene_dispatch_mode_index = 1;
    set_script_flag_bit(F_sbs14_pad14);
    set_selected_entry_state_3();
}
