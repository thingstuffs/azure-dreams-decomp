#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_index_slots.h"
#include "town/player/object.h"
#include "town/player/record.h"

/* Initializes the object state and registers its enclosing record globally. */
void init_player_object(TownPlayerRecord *player) {
    ObjectIndexSlot *slots;

    player->direction_frame_sets = town_player_direction_frame_sets;
    player->slot = TOWN_PERSON_PLAYER;
    slots = object_index_slots;
    slots[TOWN_PERSON_PLAYER].node = NODE_HEADER(player);
    slots[TOWN_PERSON_PLAYER].motion_id = 0;
}
