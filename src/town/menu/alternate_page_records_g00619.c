/* Updates page boundary indicators and refreshes the linked menu display records. */
#include "town/menu/alternate_page_records_g00619.h"
#include "town/menu.h"

/* Shows or hides the two page indicators according to the current page and its limit. */
void update_alternate_storage_page_indicators(AlternateStorageOwner *obj)
{
    AlternateStorageSource *state;

    if (obj->source->page.current > 0) {
        u32 flags;

        obj->parts[38]->handler = menu_left_marker_commands;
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
        obj->parts[39]->handler = menu_right_marker_commands;
        return;
    }

    obj->parts[39]->handler = 0;
    obj->flags |= 1;
}

/* Refresh the storage menu page: its slots, its previous and next page indicators and the ten entries from part 26
 * on. */
void refresh_storage_page_slots_and_indicators(AlternateStorageOwner *menu) {
    fill_paged_menu_slots(menu);
    update_alternate_storage_page_indicators(menu);
    populate_record_page_entries(menu);
    forward_paged_record_data(&menu->parts[26], menu);
}
