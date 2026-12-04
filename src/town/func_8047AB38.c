#include "script_symbols.h"
#include "common.h"
#include "town.h"
#include "town/player/state.h"

/* Queries the sn_open_end script flag. */
void check_open_end_script_flag(void) {
    get_script_flag_mask(sn_open_end);
}
