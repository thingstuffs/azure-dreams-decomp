#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"

/* Set F_mama_ret_first and return its previous mask. */
#include "modules/town_ovl_5ff1d0.h"

s32 test_and_set_mama_ret_first(void) {
    s32 query_result;

    query_result = get_script_flag_mask(F_mama_ret_first);
    set_script_flag_bit(F_mama_ret_first);
    return query_result;
}
