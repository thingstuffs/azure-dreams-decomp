#include "script_symbols.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* If the dispatch state is nonzero, set F_sbs01_pad13 and return 1; else return 0. */
s32 set_pad13_if_dispatch_started(void) {
    if (town_event_state->dispatchState == HOME_DISPATCH_READY) {
        return 0;
    }
    set_script_flag_bit(F_sbs01_pad13);
    return 1;
}
