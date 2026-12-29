#include "town/scene/event_buffer_data.h"
#include "town/scene/event/bar_messages.h"
#include "town/scene/event/dispatch_resources.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/event.h"
#include "town/player/state.h"

/* Clears F_bar_top and makes the object sets of the bar top the active ones. */
void clear_bar_top_flag_and_set_buffer(void) {
    clear_script_flag_bit(F_bar_top);
    bar_top_active_sets = bar_top_object_sets;
}
