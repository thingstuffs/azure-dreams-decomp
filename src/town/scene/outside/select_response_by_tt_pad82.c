#include "town/scene/record_queries.h"
#include "town/scene/condition_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"

#include "town/map/variant_data.h"

/* Return the set or clear query response for Ftt_pad82. */
u8 *select_response_by_tt_pad82(void) {
    if (get_script_flag_mask(Ftt_pad82) == 0) {
        return town_pad82_query_clear_response;
    }
    return town_pad82_query_set_response;
}
