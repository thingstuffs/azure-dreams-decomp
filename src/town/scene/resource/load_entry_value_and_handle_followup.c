#include "script_symbols.h"
#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene/entry_requests.h"
#include "shared/record_ptrs.h"
#include "town/scene/resource.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/event.h"
#include "town/scene.h"

#include "town/scene/state_data.h"

/* Loads the current entry's value, conditionally clears it, and handles the follow-up check. */
s32 load_entry_value_and_handle_followup(TownObjectSet *object, s32 entry_index) {
    scene_cell_dispatch_code = ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].state;
    if (process_checked_entry(object, entry_index) != 0) {
        ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].state = 0;
        scene_cell_dispatch_code = 0;
    }
    if (get_script_flag_mask(F_sbs14_pad20) == 0) {
        invoke_callback_event_11();
    }
    return 0;
}
