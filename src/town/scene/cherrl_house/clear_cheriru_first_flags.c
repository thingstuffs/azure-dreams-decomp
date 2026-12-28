#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"


/* Predicate of a scene choice: clears F_cheriru_first_cheriru and F_cheriru_first_nadia, and returns zero, so that only
 * the choice's flag decides. */
s32 clear_cheriru_first_flags(void) {
    clear_script_flag_bit(F_cheriru_first_cheriru);
    clear_script_flag_bit(F_cheriru_first_nadia);
    return 0;
}
