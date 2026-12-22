#include "common.h"
#include "town/shop/state.h"
#include "town/shop/object.h"
#include "town/shop/monster_status_initialization_g00634.h"


/* Clears two linked values and initializes the object's embedded data. */
void reset_monster_status_links(ShopFirstCallbackObject *status) {
    s32 slotIndex;

    for (slotIndex = 0x14; slotIndex < 0x16; slotIndex++) {
        status->parts[slotIndex]->handler = 0;
    }
    status->parts[23]->handler = status->pad_18;
    set_monster_status_panel_height(status->parts[23]->handler, 0);
}
