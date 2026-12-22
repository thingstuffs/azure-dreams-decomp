#include "town/shop.h"

/* Fill the alternate storage display's ten icon parts. */
#include "town/menu/alternate_page_records_g00619.h"

void fill_paged_menu_slots(AlternateStorageOwner *menu) {
    AlternateStorageSource *source = menu->source;

    fill_ten_paged_output_slots(&menu->parts[6], &source->page, source->entries);
}
