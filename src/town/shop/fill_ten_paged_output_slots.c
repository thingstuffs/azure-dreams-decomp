#include "common.h"
#include "engine/menu.h"
#include "town/shop.h"

/* Fills ten output slots from the current page of records, zeroing unused slots. */
void fill_ten_paged_output_slots(ItemMenuPart **part_table, StoragePage *page_info, DungeonItemEntry **record_table) {
    s32 slot;
    s32 page;
    s32 record_index;
    DungeonItemEntry *record;

    slot = 0;
    page = page_info->current;
    record_index = page * ITEM_MENU_PAGE_SIZE;

    for (; slot < ITEM_MENU_PAGE_SIZE && record_index < page_info->count; slot++, record_index++) {
        record = record_table[record_index];
        part_table[slot]->handler = lookup_item_category_mapped_value(record->kind, record->subtype);
    }
    for (; slot < ITEM_MENU_PAGE_SIZE; slot++) {
        part_table[slot]->handler = 0;
    }
}
