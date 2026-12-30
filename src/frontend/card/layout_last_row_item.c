#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/message.h"
#include "frontend/card/server_aliases.h"

/* If the dialog has choices, highlight the selected word on its last line. */
void layout_last_row_item(CardDevDialogDisplay *dialog) {
    s32 word_start;
    s32 word_length;
    s32 chars_before;
    s32 table_index = dialog->layout_index;
    s32 layout = table_index * 4;
    s32 last_index = card_dev_dialog_layouts[layout + 1] - 1;

    if (card_dev_dialog_layouts[layout + 2] != 0) {
        compute_text_word_bounds(card_layout_text_items[table_index][last_index], dialog->selection, &word_start,
                                 &word_length, &chars_before);
        configure_card_grid_entry(dialog, word_start, word_length, last_index, chars_before);
    }
}
