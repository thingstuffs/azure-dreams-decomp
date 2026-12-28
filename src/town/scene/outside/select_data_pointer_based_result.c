#include "town/scene/record_queries.h"
#include "town/scene/condition_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"


/* Returns one response while script flag Ftt_pad80 is set and another while it is clear. */
void *select_response_by_tt_pad80(void) {
    if (get_script_flag_mask(Ftt_pad80) != 0) {
        return town_pad80_query_set_response;
    }
    return town_pad80_query_clear_response;
}
