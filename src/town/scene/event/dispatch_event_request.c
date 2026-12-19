#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "shared/record_ptrs.h"


#include "town/scene/event/home_responses.h"
#include "town/scene.h"
#include "town/scene/attach_scene_event_data_and_run_callback.h"
#include "town/player/state.h"
#include "town/scene/event.h"

#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/data.h"
#include "shared/town_root.h"


/* Dispatches requests by mode, refreshing the state code before selecting a response. */
void *dispatch_event_request(struct TownObjectSet *entry, s32 entry_index, s32 mode) {
    u8 new_code;
    s32 status;
    TownEventState *event;
    TownServiceTable *services;
    TownEventState *state;

    if (mode == 0) {
        clear_script_flag_bit(F_sbs01_pad13);
        event = town_event_state;
        status = check_event_value_in_list(event->selected_entry);
        if (status == 0) {
            services = town_scene_root->services;
            status = services->callback_2D4(0);
            if (status != 2) {
                return home_default_event_response;
            }
            new_code = find_first_enabled_entry_id();
            town_event_state->selected_entry = new_code;
        }
        state = town_event_state;
        if (state->selected_entry != 0) {
            return clear_event_resource_state_and_get_buffer(state->selected_entry);
        }
        return home_default_event_response;
    }
    if (mode == 1) {
        advance_event_dispatch_state();
        return resolve_event_response_key(entry, entry_index, 1);
    }
    if (mode == 5) {
        return scene_mode_event_data;
    }
    if (mode == 4) {
        return scene_event_data;
    }
    return resolve_event_response_key(entry, entry_index, mode);
}
