#include "town/scene/flags/event_checks.h"
#include "town/scene/event/dispatch_resources.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/cherrl_outing_scene_data.h"

/* Set F_sbs48_pad15, or clear it when event_fountain_chk gives 5, then make the object sets of the outing the
 * active ones. */
void update_sbs48_pad15_flag(void) {
    if (town_scene_root->services->event_fountain_chk(0) != 5) {
        set_script_flag_bit(F_sbs48_pad15);
    } else {
        clear_script_flag_bit(F_sbs48_pad15);
    }
    cherrl_outing_active_sets = cherrl_outing_object_sets;
}
