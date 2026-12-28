/* Advance monster status opening and display spacing. */
#include "slus.h"
#include "town/shop/monster_status_opening_g00633.h"
#include "town/shop.h"
#include "town/shop/object.h"
#include "town/shop/state.h"
#include "town/shop/monster_status_idle.h"

/* Updates two display entries for the mode and adjusts their spacing. */
void layout_monster_status_entries(ItemMenuPart **parts, s32 display_mode) {
    s32 total_width = 0;
    s32 index;
    s32 spacing;
    s32 entry_id;
    ItemMenuPart *entry;

    for (index = 0; index < 2; index++) {
        entry = parts[index + 20];
        entry_id = select_opening_icon_frame(display_mode, monster_status_spacing_counts[index]);
        if (index == 0 && display_mode == 4) {
            entry_id--;
        }
        entry->handler = get_opening_icon_handler(entry_id);
        spacing = get_opening_icon_height(entry_id);
        if (spacing == 0x10) {
            entry->position->y = 0;
        } else {
            entry->position->y = total_width - index * 8;
            total_width += spacing;
        }
    }
    spacing = 0;
    if (total_width != 0) {
        spacing = total_width - 0x14;
    }
    set_monster_status_panel_height(parts[23]->handler, spacing);
}

/* Advance the object's five-step sequence, then reset it and set its next handler. */
void advance_monster_status_opening(ShopFirstCallbackObject *status) {
    s16 step;

    step = status->opening_step;
    if (step < 5) {
        layout_monster_status_entries(status->parts, step);
        status->opening_step++;
        return;
    }
    build_monster_status_display(status);
    status->first_callback = noop_monster_status_idle;
}
