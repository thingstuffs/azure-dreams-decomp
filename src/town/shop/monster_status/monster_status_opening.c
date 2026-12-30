/* Advance monster status opening and display spacing. */
#include "slus.h"
#include "town/shop/monster_status/monster_status_opening.h"
#include "town/shop.h"
#include "town/shop/object.h"
#include "town/shop/state.h"
#include "town/shop/monster_status_idle.h"

/* Updates two display entries for the mode and adjusts their spacing. */
void layout_monster_status_entries(ItemMenuPart **parts, s32 opening_step) {
    s32 total_height = 0;
    s32 index;
    s32 spacing;
    s32 entry_id;
    ItemMenuPart *entry;

    for (index = 0; index < 2; index++) {
        entry = parts[index + TOWN_STATUS_OPENING_BASE];
        entry_id = select_opening_icon_frame(opening_step, monster_status_spacing_counts[index]);
        if (index == 0 && opening_step == STATUS_LAST_SPACING_STEP) {
            entry_id--;
        }
        entry->handler = get_opening_icon_handler(entry_id);
        spacing = get_opening_icon_height(entry_id);
        if (spacing == 0x10) {
            entry->position->y = 0;
        } else {
            entry->position->y = total_height - index * 8;
            total_height += spacing;
        }
    }
    spacing = 0;
    if (total_height != 0) {
        spacing = total_height - 0x14;
    }
    set_monster_status_panel_height(parts[TOWN_STATUS_PANEL]->handler, spacing);
}

/* Lays out the status entries over five calls; on the next it builds the status display and switches to the idle
 * callback. */
void advance_monster_status_opening(ShopFirstCallbackObject *status) {
    s16 step;

    step = status->opening_step;
    if (step < STATUS_SPACING_STEP_COUNT) {
        layout_monster_status_entries(status->parts, step);
        status->opening_step++;
        return;
    }
    build_monster_status_display(status);
    status->first_callback = noop_monster_status_idle;
}
