#include "common.h"
#include "shared/town_event_state.h"
#include "town/scene/event.h"

typedef struct TownStateEntry {
    u8 pad_00[0x8];
    s32 choice_data;
    u8 pad_0C[0x4];
} TownStateEntry;

typedef struct TownStateEntryTable {
    u8 pad_00[0x10];
    TownStateEntry *entries;
} TownStateEntryTable;

extern s32 prepare_selected_entry_buffer(); /* Unprototyped: uses the value as a pointer where the definition has an integer (or the reverse) */

/* In selection mode three, stores the buffer prepared for town_event_state->saved_entry in the indexed entry and returns zero. Otherwise returns one. */
s32 store_prepared_buffer_if_mode_three(TownStateEntryTable *table, s32 index) {
    if (town_event_state->selection_mode == 3) {
        table->entries[index].choice_data = prepare_selected_entry_buffer(town_event_state->saved_entry);
        return 0;
    }
    return 1;
}
