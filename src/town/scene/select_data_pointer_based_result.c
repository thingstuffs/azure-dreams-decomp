#include "town/scene/record_queries.h"
#include "town/scene/condition_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"


/* Select a data pointer based on the result of querying 0xD81. */
void *select_data_pointer_based_result(void) {
    if (get_script_flag_mask(Ftt_pad80) != 0) {
        return town_pad80_query_set_response;
    }
    return town_pad80_query_clear_response;
}
