#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/message.h"
#include "frontend/card/server_aliases.h"

/* Resolve and apply the last table entry when the object's table is enabled. */
void layout_last_row_item(CardDevDialogDisplay *dialog) {
    s32 resolved_a;
    s32 resolved_b;
    s32 resolved_c;
    s32 table_index = dialog->layout_index;
    s32 layout = table_index * 4;
    s32 last_index = card_dev_dialog_layouts[layout + 1] - 1;

    if (card_dev_dialog_layouts[layout + 2] != 0) {
        find_text_word_bounds(card_layout_text_items[table_index][last_index], dialog->selection, &resolved_a, &resolved_b, &resolved_c);
        configure_card_grid_entry(dialog, resolved_a, resolved_b, last_index, resolved_c);
    }
}
