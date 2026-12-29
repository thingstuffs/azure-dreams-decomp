#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/load.h"
#include "frontend/card/save_slot.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/service.h"

/* Ask before overwriting an occupied slot, or save to an empty slot with at least three blocks free. Otherwise show
 * space advice based on whether any saves exist. */
void route_save_destination_choice(CardDevSaveDestinationScreen *screen) {
    if (card_slot_header_cache[screen->selection].marker != 0) {
        NODE_HEADER(screen)->update_callback = card_dev_enter_overwrite_confirmation;
        return;
    }
    if (card_dev_get_remaining_block_summary() >= CARD_SAVE_BLOCKS) {
        NODE_HEADER(screen)->update_callback = card_dev_enter_saving_progress;
        return;
    }
    if (card_dev_count_cached_slots() != 0) {
        card_dev_enter_overwrite_space_advice(screen);
        return;
    }
    card_dev_enter_card_space_advice(screen);
}
