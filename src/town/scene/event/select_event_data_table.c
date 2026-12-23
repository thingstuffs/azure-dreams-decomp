#include "town/scene/event_lookup_data.h"
#include "town/scene/event/home_dispatch_data.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"


/* Selects a byte table, using the current state to offset selector 2's table. */
u8 *select_event_data_table(s32 unused, s32 selector)
{
    u8 *table;

    if (selector == 9) {
        return home_dispatch_selector_nine_ten_data;
    }
    if (selector == 10) {
        return home_dispatch_selector_nine_ten_data;
    }
    if (selector >= 3 && selector <= 8) {
        return home_dispatch_selector_three_to_eight_data;
    }
    if (selector != 2) {
        table = home_event_dispatch_argument_pairs;
    } else {
        table = home_event_dispatch_argument_pairs + (town_event_state->selected_entry * 4);
    }
    return table;
}
