#include "frontend/card/server_imports.h"
#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"


/* Run the slot setup sequence with the two shared data tables. */
void card_dev_init_slot_rows(CardDevSlotMenu *panel) {
    card_dev_layout_two_rows_callbacks(panel);
    card_dev_layout_two_rows(panel);
    card_boot_update_slot_outputs(panel, card_dev_initial_slot_enabled_flags, card_dev_initial_slot_selected_flags);
    card_dev_update_slot_pair_rows(panel);
}
