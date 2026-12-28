#include "town/scene/entry_flag_queries.h"
#include "town/scene/map_selection_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"


/* Toggle Ftt_pad34 and return the data that matches its new state, so that calls alternate. */
void *select_alternating_handler_data(void) {
    if (get_script_flag_mask(Ftt_pad34) != 0) {
        clear_script_flag_bit(Ftt_pad34);
        return town_alternating_flag_clear_data;
    }
    set_script_flag_bit(Ftt_pad34);
    return town_alternating_flag_set_data;
}
