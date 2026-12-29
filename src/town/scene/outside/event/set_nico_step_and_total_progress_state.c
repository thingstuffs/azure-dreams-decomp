#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"


/* Sets F_s04_niko_step, then calls set_total_progress_state. */
void set_nico_step_and_total_progress_state(void) {
    set_script_flag_bit(F_s04_niko_step);
    set_total_progress_state();
}
