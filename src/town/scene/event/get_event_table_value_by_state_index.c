#include "shared/town_event_state.h"
typedef unsigned char u8;
typedef int s32;

extern s32 town_saved_entry_values[];

/* Returns the table entry indexed by town_event_state->saved_entry. */
s32 get_event_table_value_by_state_index(void)
{
    return town_saved_entry_values[town_event_state->saved_entry];
}
