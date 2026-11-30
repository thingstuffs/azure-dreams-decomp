/* Recovered retail twin. */
#include "common.h"
#include "shared/object_index_slots.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "shared/runtime_dispatch.h"
#include "town.h"
#include "town/player.h"




/*
 * Selects the linked handler table, clears the indexed object slot, and installs D_80099AC4 with
 * count 0x20.
 */
#include "town/player/action_initializers.h"

void init_player_countdown_action(TownObjectRecord *object, void *unused, void *handler_context) {
    dispatch_selected_entry_if_nonzero(object->handler_entries[7], object, handler_context);
    object_index_slots[object->index_slot].motion_id = 0;
    object->unk_04 = tick_player_countdown;
    object->unk_0A = 0x20;
}
