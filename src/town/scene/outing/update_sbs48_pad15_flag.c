#include "town/scene/flags/event_checks.h"
#include "town/scene/event/dispatch_resources.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/cherrl_outing_scene_data.h"

/* Ask the scene object for its mode and raise the matching 0xBE9 event, then arm the next handler. */
void update_sbs48_pad15_flag(void) {
    if (town_scene_root->services->event_fountain_chk(0) != 5) {
        set_script_flag_bit(F_sbs48_pad15);
    } else {
        clear_script_flag_bit(F_sbs48_pad15);
    }
    sbs48_active_object_sets = &sbs48_pad15_next_data;
}
