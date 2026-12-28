#include "common.h"
#include "m2c_compat.h"
#include "town/scene/event.h"
#include "town/scene/event/home_responses.h"


/* Clear home_selected_event_in_ending and return the address of home_selected_event_response. */
u8 *clear_home_ending_and_get_event_response(s32 unused_selected_entry) {
    home_selected_event_in_ending = 0;
    return home_selected_event_response;
}
