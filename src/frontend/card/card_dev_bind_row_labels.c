#include "common.h"
#include "frontend/card.h"
#include "frontend/card/command_panel.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "engine/text.h"

/* Put the four row label texts of the devkit command panel into its labels. */
void card_dev_bind_row_labels(CardDevCommandPanel *panel) {
    u8 **labels;
    s32 entry_index;

    entry_index = 0;
    labels = card_dev_command_panel_row_label_pointers;
    while (entry_index < CARD_OPTION_COUNT) {
        card_server_decode_fullwidth_text(panel->labels[entry_index], labels[entry_index], CARD_TEXT_NORMAL);
        entry_index++;
    }
}
