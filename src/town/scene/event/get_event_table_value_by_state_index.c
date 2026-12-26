#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/event/saved_entry_data.h"

/* Returns the table entry indexed by town_event_state->saved_entry. */
s32 get_event_table_value_by_state_index(void)
{
    return town_saved_entry_values[town_event_state->saved_entry];
}
