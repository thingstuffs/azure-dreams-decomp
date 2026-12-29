#include "town/player/carry_item.h"
#include "town/player/record.h"
#include "shared/object_node.h"
#include "town/player.h"


/* Run plt_carry_on_chk_ext using the global record and its context values. */
struct DungeonItemEntry *plt_carry_on_chk_ext(void) {
    TownPlayerRecord *player = &town_player_record;
    ObjectNodeHeader *node = NODE_HEADER(player);


    return get_linked_carry_item_data(player, node->position, node->sprite);
}
