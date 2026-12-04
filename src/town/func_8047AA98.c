#include "script_symbols.h"
#include "common.h"
#include "town.h"
#include "town/player/state.h"


/* Queries the sn_open_sekkyo_end script flag. */
void run_event_14(void) {
    get_script_flag_mask(sn_open_sekkyo_end);
}
