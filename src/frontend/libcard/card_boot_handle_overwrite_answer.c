#include "shared/object_node.h"
#include "common.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"

/* card_boot_enter_saving_progress is a placed copy of enter_card_write_progress. */

/* Goes back to the choice of a save slot when overwrite_answer is nonzero, otherwise enters the saving progress. */
void card_boot_handle_overwrite_answer(CardSaveMenuBody *menu) {
    if (menu->overwrite_answer != 0) {
        NODE_HEADER(menu)->update_callback = card_boot_update_save_slot_menu_input;
        return;
    }
    card_boot_enter_saving_progress(menu);
}
