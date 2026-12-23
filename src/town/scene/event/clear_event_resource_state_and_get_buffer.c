#include "common.h"
#include "m2c_compat.h"
#include "town/scene/event.h"

extern s32 home_selected_event_in_ending;
extern u8 home_selected_event_response[];

/* Clear home_selected_event_in_ending and return the address of home_selected_event_response. */
u8 *clear_event_resource_state_and_get_buffer(s32 unused_selected_entry) {
    home_selected_event_in_ending = 0;
    return home_selected_event_response;
}
