#include "common.h"
#include "frontend/card.h"
#include "frontend/card/command_panel.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"


// Process four entries spaced 0x3C bytes apart using consecutive table values.
void card_dev_bind_row_labels(CardDevCommandPanel *panel) {
    u8 **labels;
    s32 entry_index;

    entry_index = 0;
    labels = &card_dev_command_panel_row_label_pointers;
    do {
        func_80051B50(panel->labels[entry_index], *labels, 1);
        labels++;
        entry_index++;
    } while (entry_index < 4);
}
