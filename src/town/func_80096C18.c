/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
#include "shared/town_handler_entries.h"
#include "shared/town_handler.h"
#include "town.h"

extern s32 D_8009221C;

/* Selects action_object_handler_table and installs D_8009221C. */
void initialize_action_object(TownPlayerRecord *record, struct ObjectPosition *ptr, void *ptr2) {
    dispatch_selected_entry_if_nonzero(action_object_handler_table, record, ptr2);
    record->action_callback = &D_8009221C;
}
