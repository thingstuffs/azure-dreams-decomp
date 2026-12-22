#include "script_symbols.h"
#include "town/scene/event/dispatch_resources.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/event/home_bath_script.h"
#include "town/player/state.h"

extern u8 scene_event_data[];
extern s32 *D_80017760;


/* Flip the current slot's toggle byte, point the dispatcher at the matching handler and raise two events. */
void toggle_active_scene_event(void) {
    u8 *toggle;
    TownResourceContext *state;
    s32 event;
    TownPositionState *dispatch_base;
    TownPositionState *dispatch_base_2;

    state = town_scene_root;
    D_80017760 = &scene_toggle_event_data;
    toggle = ((s32)state->event_data) + (state->entry_index * 8);
    if (*toggle != 0) {
        dispatch_base_2 = state->position;
        dispatch_base_2->default_script = home_bath_alt_default_script;
    } else {
        dispatch_base = state->position;
        dispatch_base->default_script = scene_event_data;
    }
    event = 0x7E;
    *toggle = (*toggle + 1) & 1;
    clear_script_flag_bit(event);
    clear_script_flag_bit(F_act_sun);
}
