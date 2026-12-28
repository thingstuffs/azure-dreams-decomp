#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/player/state.h"



/* Pass vivian_outing_service_270_input to town service event_tori_in, then set F_sbs48_pad01. */
void run_vivian_outing_service_and_set_pad01(void) {
    town_scene_root->services->event_tori_in(&vivian_outing_service_270_input);
    set_script_flag_bit(F_sbs48_pad01);
}
