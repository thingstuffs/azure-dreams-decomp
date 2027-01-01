#include "frontend/card/server_imports.h"
#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

/* Lay out both choices and their cursors, apply the initial slot flags and refresh the display. */
void card_dev_init_slot_pair(CardDevSlotMenu *panel) {
    card_dev_layout_choice_pair_sprites(panel);
    card_dev_layout_choice_pair_cursors(panel);
    card_dev_set_paired_choice_animations(panel, card_dev_initial_slot_enabled_flags,
                                          card_dev_initial_slot_update_flags);
    card_dev_refresh_slot_pair_display(panel);
}
