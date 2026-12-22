#include "common.h"
#include "shared/object_node.h"
#include "shared/object_index_slots.h"
#include "town/player/object.h"
#include "town/player/record.h"


/* Initializes the object state and registers its enclosing record globally. */
void initialize_player_object(TownPlayerRecord *player) {
    ObjectIndexSlot *slots;

    player->handler_entries = town_player_handler_entries;
    player->slot = 1;
    slots = object_index_slots;
    slots[1].object = NODE_HEADER(player);
    slots[1].motion_id = 0;
}
