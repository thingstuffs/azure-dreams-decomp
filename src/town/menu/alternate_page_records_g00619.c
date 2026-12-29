/* Refresh the storage slots and page entries. Show the left and right markers only when there is a page in that
 * direction. */
#include "town/menu/alternate_page_records_g00619.h"
#include "town/menu.h"

/* Shows or hides the two page indicators according to the current page and its limit. */
void update_alternate_storage_page_indicators(AlternateStorageOwner *obj)
{
    ItemMenuInputObject *source;

    if (obj->source->groups[ITEM_MOVE_MENU_ITEMS].current > 0) {
        u32 flags;

        obj->parts[ITEM_PART_PREVIOUS_PAGE]->handler = menu_left_marker_commands;
        flags = obj->flags;
        flags &= ~2;
        obj->flags = flags;
    } else {
        obj->parts[ITEM_PART_PREVIOUS_PAGE]->handler = 0;
        obj->flags |= 2;
    }
    source = obj->source;
    if (source->groups[ITEM_MOVE_MENU_ITEMS].current < source->groups[ITEM_MOVE_MENU_ITEMS].last) {
        obj->flags &= -2;
        obj->parts[ITEM_PART_NEXT_PAGE]->handler = menu_right_marker_commands;
        return;
    }

    obj->parts[ITEM_PART_NEXT_PAGE]->handler = 0;
    obj->flags |= 1;
}

/* Refresh the storage menu page: its slots, its previous and next page indicators and the ten entries from part 26
 * on. */
void refresh_storage_page_slots_and_indicators(AlternateStorageOwner *menu) {
    fill_paged_menu_slots(menu);
    update_alternate_storage_page_indicators(menu);
    populate_record_page_entries(menu);
    forward_paged_record_data(&menu->parts[ITEM_PART_LABEL_BASE], menu);
}
