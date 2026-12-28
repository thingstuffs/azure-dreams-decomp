#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Set F_s24_door_open, clear the first-meeting flags of Cherrl and Nadia and return 0. */
s32 open_s24_door_and_reset_cherrl_firsts(void) {
    set_script_flag_bit(F_s24_door_open);
    clear_script_flag_bit(F_cheriru_first_cheriru);
    clear_script_flag_bit(F_cheriru_first_nadia);
    clear_script_flag_bit(F_cheriru_first_nadia2);
    return 0;
}
