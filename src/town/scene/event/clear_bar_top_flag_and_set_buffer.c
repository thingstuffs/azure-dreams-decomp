#include "town/scene/event_buffer_data.h"
#include "town/scene/event/dispatch_resources.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Clears F_bar_top and points the response slot at the fixed buffer. */
void clear_bar_top_flag_and_set_buffer(void) {
    clear_script_flag_bit(F_bar_top);
    D_8001B170 = &bar_top_reset_response;
}
