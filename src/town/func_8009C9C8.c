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

void init_player_countdown_action(TownPlayerRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(object->handler_entries[7], object, sprite);
    object_index_slots[object->slot].motion_id = 0;
    object->sub_callback = tick_player_countdown;
    object->timer = 0x20;
}
