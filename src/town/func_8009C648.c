/* Recovered retail twin. */
#include "common.h"
#include "shared/object_index_slots.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town.h"
#include "town/data.h"


/*
 * Selects the table from the linked record, clears the indexed object slot, and installs
 * record_action_update_address with count 0x15.
 */
#include "town/player/action_initializers.h"

void init_twenty_one_tick_record_action(TownObjectRecord *object, void *unused, void *handler_context) {
    dispatch_selected_entry_if_nonzero(object->handler_entries[4], object, handler_context);
    object_index_slots[object->index_slot].motion_id = 0;
    object->unk_04 = &record_action_update_address;
    object->unk_0A = 0x15;
}
