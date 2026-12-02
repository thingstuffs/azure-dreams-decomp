#include "town/player/carry_item.h"
#include "town/player/record.h"
#include "shared/object_node.h"
#include "town/player.h"


/* Run plt_carry_on_chk_ext using the global record and its context values. */
void *plt_carry_on_chk_ext(void) {
    TownPlayerRecord *record = &scene_object_payload_alias;
    ObjectNodeHeader *node = NODE_HEADER(record);


    return get_linked_carry_item_data(record, node->position, node->sprite);
}
