#include "script_symbols.h"
#include "town/scene/event/dispatch_resources.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/event/home_bath_script.h"
#include "town/player/state.h"

#include "town/scene/event_buffer_data.h"


/* Flip the current slot's toggle byte, point the dispatcher at the matching handler and raise two events. */
void toggle_active_scene_event(void) {
    u8 *toggle;
    TownResourceContext *state;

    state = town_scene_root;
    scene_toggle_active_object_sets = scene_toggle_event_data;
    toggle = &state->event_data[state->entry_index].toggle;
    if (*toggle != 0) {
        state->position->default_script = home_bath_alt_default_script;
    } else {
        state->position->default_script = scene_event_data;
    }
    *toggle = (*toggle + 1) & 1;
    clear_script_flag_bit(0x7E);
    clear_script_flag_bit(F_act_sun);
}
