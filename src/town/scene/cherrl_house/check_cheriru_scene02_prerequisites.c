#include "town/scene/flags/event_checks.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_pointees.h"
#include "town/scene/event.h"
#include "town/player/state.h"




/* With F_sbs24_top and F_cheriru_scene02_0 set and pad00 clear, set pad07, install the scene 02 script and return
 * 1. Otherwise clear Cherrl's and Nadia's first-meeting flags and return 0. */
s32 check_cherrl_scene02_prerequisites(void) {
    if ((get_script_flag_mask(F_sbs24_top) != 0) &&
        (get_script_flag_mask(F_sbs24_pad00) == 0) &&
        (get_script_flag_mask(F_cheriru_scene02_0) != 0)) {
        set_script_flag_bit(F_sbs24_pad07);
        town_scene_root->position->default_script =
            cherrl_house_scene02_default_script;
        return 1;
    }
    clear_script_flag_bit(F_cheriru_first_cheriru);
    clear_script_flag_bit(F_cheriru_first_nadia);
    return 0;
}
