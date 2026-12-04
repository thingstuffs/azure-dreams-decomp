#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"


/* Clears F_cheriru_first_cheriru and F_cheriru_first_nadia, then returns zero. */
s32 clear_cheriru_first_flags(void) {
    clear_script_flag_bit(F_cheriru_first_cheriru);
    clear_script_flag_bit(F_cheriru_first_nadia);
    return 0;
}
