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
#include "town/map/sound_selection_g00648.h"


/* Reset the town events and set the default script, preferring a saved one for this entry; calls two services first
 * unless Fp_pool_open is set. */
void restore_pending_town_event(void) {
    u8 *pending;
    TownResourceContext *root;

    if (get_script_flag_mask(Fp_pool_open) == 0) {
        town_scene_root->services->pool_clut_store(0);
        town_scene_root->services->town_se_reserve(TOWN_SOUND_UNSET, TOWN_SOUND_CLEAR);
    }
    clear_pool_event_flags();
    root = town_scene_root;
    root->position->default_script = pending_event_default_script;
    /* In the pool scene the saved entry holds the place where a pool script goes on at the next visit: the script
     * stores it through set_current_entry_value and this routine takes it. TownResourceContext.entry_index selects
     * the entry. */
    pending = root->event_data[root->entry_index].pending_script;
    if (pending != NULL) {
        root->position->default_script = pending;
        root->event_data[root->entry_index].pending_script = NULL;
    }
    pending_event_active_sets = scene_pending_event_reset_data;
}
