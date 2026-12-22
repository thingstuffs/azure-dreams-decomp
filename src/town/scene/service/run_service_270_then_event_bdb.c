#include "town/data.h"
#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/player/state.h"



/* Pass vivian_outing_service_270_input to the state callback, then run operation 0xBDB. */
void run_service_270_then_event_bdb(void) {
    town_scene_root->services->callback_270(&vivian_outing_service_270_input);
    set_script_flag_bit(F_sbs48_pad01);
}
