#include "town/scene/event_lookup_data.h"
#include "town/scene/event/home_dispatch_data.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"


/* Selects the stream and sequence of the event; for selector 2 the current state selects the entry. */
TownEventArgumentPair16 *select_event_data_table(s32 unused, s32 selector)
{
    TownEventArgumentPair16 *argument_pair;

    if (selector == HOME_EVENT_NIKO_MORNING) {
        return home_event_dispatch_argument_pairs + 1;
    }
    if (selector == HOME_EVENT_NIKO_STEP) {
        return home_event_dispatch_argument_pairs + 1;
    }
    if (selector >= HOME_EVENT_VELDIL_FIRST && selector <= HOME_EVENT_RETURN_FAILED_EMPTY) {
        return home_dispatch_selector_three_to_eight_data;
    }
    if (selector != HOME_EVENT_SELECTED) {
        argument_pair = home_event_dispatch_argument_pairs;
    } else {
        argument_pair = home_event_dispatch_argument_pairs + town_event_state->selected_entry;
    }
    return argument_pair;
}
