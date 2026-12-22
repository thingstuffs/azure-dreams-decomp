/* Updates page boundary indicators and refreshes the linked menu display records. */
#include "town/menu/alternate_page_records_g00619.h"
#include "town/menu.h"

/* Shows or hides the two page indicators according to the current page and its limit. */
void update_alternate_menu_page_bounds(AlternateStorageOwner *obj)
{
    AlternateStorageSource *state;

    if (obj->source->page.current > 0) {
        u32 flags;

        obj->parts[38]->handler = item_menu_primary_page_data;
        flags = obj->flags;
        flags &= ~2;
        obj->flags = flags;
    } else {
        obj->parts[38]->handler = 0;
        obj->flags |= 2;
    }
    state = obj->source;
    if (state->page.current < state->page.last) {
        obj->flags &= -2;
        obj->parts[39]->handler = card_selection_display_data;
        return;
    }

    obj->parts[39]->handler = 0;
    obj->flags |= 1;
}

/* Update the linked record components and finalize the data at offset 0x68. */
void update_paged_menu_record(AlternateStorageOwner *menu) {
    fill_paged_menu_slots(menu);
    update_alternate_menu_page_bounds(menu);
    populate_record_page_entries(menu);
    forward_paged_record_data(&menu->parts[26], menu);
}
