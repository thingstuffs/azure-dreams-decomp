#include "common.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"

/* Store the item list menu's owner, the position of the chosen item, entry count and IDs, and initialize its row panel. */
void init_item_menu_record_fields(ItemMenuTransition *transition, ObjectNodeHeader *owner, s32 item_index,
                                  s32 entry_count, u8 *entry_ids) {
    transition->owner = owner;
    transition->item_index = item_index;
    transition->motion.entry_count = entry_count;
    transition->entry_ids = entry_ids;
    init_item_menu_sub_record_pair(&transition->row_panel);
}
