/* Recovered retail twin. */
#include "common.h"
#include "town/player/record.h"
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
#include "town/player/object.h"

void init_twenty_one_tick_record_action(TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(object->handler_entries[4], object, sprite);
    object_index_slots[object->slot].motion_id = 0;
    object->sub_callback = &record_action_update_address;
    object->timer = 0x15;
}
