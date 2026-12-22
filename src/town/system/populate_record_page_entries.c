#include "town/shop/item.h"
#include "town/shop/storage_menu.h"
#include "town.h"
#include "town/menu/alternate_page_records_g00619.h"

/* Refresh the alternate storage menu's ten text parts. */
void populate_record_page_entries(AlternateStorageOwner *menu) {
    AlternateStorageSource *source;

    func_800B39E4(menu->parts);
    source = menu->source;
    populate_paged_entries_with_brightness(&menu->parts[16], &source->page, source->entries);
}
