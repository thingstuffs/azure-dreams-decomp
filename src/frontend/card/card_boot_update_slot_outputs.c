#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

/* Update or clear each changed slot's cursor according to card presence. Refresh the pair if either slot changed. */
void card_dev_set_paired_choice_animations(CardDevSlotMenu *panel, s32 *enabled, s32 *changed) {
    s32 slot;
    s32 updated;
    CardMenuDisplayNode *output;

    updated = 0;
    slot = 0;
    do {
        if (changed[slot] != 0) {
            output = &panel->entry_table[slot + 2]->display;
            updated = 1;
            if (enabled[slot] != 0) {
                card_server_initialize_scaled_entry_cursor(&panel->cursors[slot], &card_dev_choice_cursor_data,
                                                           &output->draw_commands);
            } else {
                output->draw_commands = NULL;
                panel->cursors[slot].output = NULL;
            }
        }
        slot++;
    } while (slot < 2);

    if (updated != 0) {
        card_dev_refresh_slot_pair_display(panel);
    }
}
