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
    /* BYTES: D_80408ADD is card_dev_dialog_layouts + 1; bytes 1 and 2 of the row taken from the array need a larger frame. */
    s32 last_index = D_80408ADD[table_index][0] - 1;

    if (D_80408ADD[table_index][1] != 0) {
        find_text_word_bounds(card_layout_text_items[table_index][last_index], dialog->selection, &resolved_a, &resolved_b, &resolved_c);
        position_object_record_and_update_row(dialog, resolved_a, resolved_b, last_index, resolved_c);
    }
}
