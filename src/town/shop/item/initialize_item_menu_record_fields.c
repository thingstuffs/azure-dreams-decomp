#include "common.h"
#include "town/shop/item.h"
#include "town/shop/item_menu_cursor_transition_g00601.h"


/* Store the item list menu's owner, display configuration, entry count and IDs, and initialize its row panel. */
void initialize_item_menu_record_fields(ItemMenuTransition *transition, ObjectNodeHeader *owner, s32 value_34, s32 value_28, u8 *entry_ids) {
    transition->owner = owner;
    transition->display_config = value_34;
    transition->motion.entry_count = value_28;
    transition->entry_ids = entry_ids;
    init_item_menu_sub_record_pair(&transition->row_panel);
}
