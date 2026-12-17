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
        return D_800178FC;
    }
    if (selector == 10) {
        return D_800178FC;
    }
    if ((u32)(selector - 3) < 6U) {
        return D_80017918;
    }
    if (selector != 2) {
        table = home_event_dispatch_argument_pairs;
    } else {
        table = home_event_dispatch_argument_pairs + (town_event_state->selected_entry * 4);
    }
    return table;
}
