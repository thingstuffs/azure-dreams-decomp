#include "common.h"
#include "town/scene/event.h"
#include "town/scene/event/home_responses.h"

/* Returns the value of home_selected_event_in_ending. */
s32 get_home_ending_selection_flag(void) {
    return home_selected_event_in_ending;
}
