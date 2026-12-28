#include "script_symbols.h"
#include "town/scene/event/dispatch_resources.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"
#include "town/scene/event_state_dispatch_g00731.h"
#include "common.h"
#include "m2c_compat.h"
#include "town/scene/event.h"
#include "town/player/state.h"


#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/data.h"


/* Reset the town events and set the default script, preferring a saved one for this entry; calls two services first
 * unless Fp_pool_open is set. */
void restore_pending_town_event(void) {
    void *pending;
    TownResourceContext *state;

    if (get_script_flag_mask(Fp_pool_open) == 0) {
        town_scene_root->services->pool_clut_store(0);
        town_scene_root->services->town_se_reserve(-1, -5);
    }
    clear_pool_event_flags();
    state = town_scene_root;
    state->position->default_script = pending_event_default_script;
    /* In the pool scene the saved entry holds the place where a pool script goes on at the next visit: the script
     * stores it through set_current_entry_value and this routine takes it. TownResourceContext.entry_index selects
     * the entry. */
    pending = *(void **)&state->event_data[state->entry_index];
    if (pending != NULL) {
        state->position->default_script = pending;
        *(void **)&state->event_data[state->entry_index] = NULL;
    }
    pending_event_active_sets = scene_pending_event_reset_data;
}
