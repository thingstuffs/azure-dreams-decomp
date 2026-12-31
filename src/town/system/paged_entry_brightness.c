#include "town/shop/item.h"
#include "common.h"
#include "engine/item.h"
#include "engine/util.h"
#include "town/shop/storage_menu.h"
#include "town/shop/storage/bag_page_slots_and_indicators.h"
#include "shared/item_ids.h"

/* Loads up to ten item displays for the current page, dimming entries of kind ITEM_KIND_FAMILIAR. */
static void populate_paged_entries_with_brightness(ItemMenuPart **entries, StoragePage *page_info,
                                                   DungeonItemEntry **source_table) {
    s32 text_style;
    const char *label;
    s32 source_index = page_info->current * ITEM_MENU_PAGE_SIZE;
    s32 i;

    for (i = 0; i < ITEM_MENU_PAGE_SIZE && source_index < page_info->count; i++, source_index++) {
        label = get_item_label_and_text_style(source_table[source_index], &text_style);
        entries[i]->handler = create_label_glyph_entries(label, text_style);
        if (source_table[source_index]->kind == ITEM_KIND_FAMILIAR) {
            entries[i]->position->color.c.r = 0x40;
            entries[i]->position->color.c.g = 0x40;
            entries[i]->position->color.c.b = 0x40;
        } else {
            entries[i]->position->color.c.r = COLOR_NEUTRAL_LEVEL;
            entries[i]->position->color.c.g = COLOR_NEUTRAL_LEVEL;
            entries[i]->position->color.c.b = COLOR_NEUTRAL_LEVEL;
        }
    }
}
/* Refresh the alternate storage menu's ten text parts. */
void populate_record_page_entries(AlternateStorageOwner *menu) {
    ItemMenuInputObject *source;

    clear_item_menu_entry_groups_b(menu->parts);
    source = menu->source;
    populate_paged_entries_with_brightness(&menu->parts[ITEM_PART_NAME_BASE], &source->groups[ITEM_MOVE_MENU_ITEMS],
                                           source->lists[ITEM_MOVE_MENU_ITEMS]);
}
