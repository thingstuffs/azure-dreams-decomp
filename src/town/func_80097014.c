/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"

extern s32 town_timed_state_address;

void init_timed_dispatch_action(TownPlayerRecord *record, struct ObjectPosition *unused_position, void *handler_context) {
    dispatch_selected_entry_if_nonzero(counted_action_handler_table, record, handler_context);
    record->action_callback = &town_timed_state_address;
    record->timer = 0xA;
}
