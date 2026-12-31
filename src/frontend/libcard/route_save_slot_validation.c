#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard/interfaces.h"

#include "frontend/libcard/save_slot_files.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "main.h"

/* Ask before overwriting an occupied save slot. For an empty slot, start the write with at least three free blocks
 * or handle insufficient space. */
void route_save_slot_validation(CardSaveMenuBody *menu) {
    if (card_save_slot_metadata[menu->selection].marker != 0) {
        (NODE_HEADER(menu))->update_callback = card_boot_enter_overwrite_confirmation;
        return;
    }
    if (card_boot_get_remaining_block_summary() >= CARD_SAVE_BLOCKS) {
        (NODE_HEADER(menu))->update_callback = card_boot_enter_saving_progress;
        return;
    }
    if (card_boot_count_cached_slots() != 0) {
        card_boot_enter_insufficient_space_advice(menu);
        return;
    }
    card_boot_enter_no_space_card_notice(menu);
}
