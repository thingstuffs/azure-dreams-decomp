#include "common.h"
#include "town/shop/state.h"
#include "town/shop/object.h"
#include "town/shop/monster_status_initialization_g00634.h"

/* Clear the two opening icons and attach the embedded status panel to part 23 at zero height. */
void reset_monster_status_links(ShopFirstCallbackObject *status) {
    s32 slotIndex;

    for (slotIndex = TOWN_STATUS_OPENING_BASE; slotIndex < 0x16; slotIndex++) {
        status->parts[slotIndex]->handler = NULL;
    }
    status->parts[TOWN_STATUS_PANEL]->handler = &status->panel;
    set_monster_status_panel_height(status->parts[TOWN_STATUS_PANEL]->handler, 0);
}
