#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/message.h"
#include "frontend/card/server_aliases.h"

/* If the dialog has choices, highlight the selected word on its last line. */
void card_dev_update_message_choice_highlight(CardDevDialogDisplay *dialog) {
    s32 word_start;
    s32 word_length;
    s32 chars_before;
    s32 table_index = dialog->layout_index;
    s32 last_index = card_dev_dialog_layouts[table_index].line_count - 1;

    if (card_dev_dialog_layouts[table_index].choice_count != 0) {
        card_dev_measure_dialog_choice_word(card_layout_text_items[table_index][last_index], dialog->selection,
                                            &word_start, &word_length, &chars_before);
        card_dev_position_dialog_selection_marker(dialog, word_start, word_length, last_index, chars_before);
    }
}
