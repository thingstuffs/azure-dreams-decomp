#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard/interfaces.h"


#include "modules/main_server_ship_interfaces.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "main.h"


/* Picks the next step for the slot chosen to copy to: overwrite confirmation if it is used, copying if 3 blocks are
 * free, else a no space path. */
void route_save_slot_validation(CardSaveMenuBody *menu) {
    if (card_save_slot_metadata[menu->selection].marker != 0) {
        (NODE_HEADER(menu))->update_callback = card_boot_enter_overwrite_confirmation;
        return;
    }
    if (card_boot_get_remaining_block_summary() >= 3) {
        (NODE_HEADER(menu))->update_callback = enter_card_write_progress;
        return;
    }
    if (card_boot_count_cached_slots() != 0) {
        card_boot_enter_insufficient_space_advice(menu);
        return;
    }
    func_800264D8(menu);
}
