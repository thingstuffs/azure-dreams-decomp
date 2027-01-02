/* Highlight the selected word in a card dialog. */
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/message.h"
#include "frontend/card/message_display.h"
#include "frontend/card/server_menu.h"

/* Sets the linked record X halfword to twice column_tripled minus half the object width plus 162. */
static __inline__ void store_first_coord(
    CardChoiceDisplayNode *node,
    CardDevDialogDisplay *dialog,
    u32 column_tripled) {
    node->block->fields.x =
        (column_tripled << 1) - (dialog->width / 2) + 162;
}

/* Sets the linked record Y halfword to row times 17 minus half the object height plus 122. */
static __inline__ void store_second_coord(CardChoiceDisplayNode *node, CardDevDialogDisplay *dialog, s32 row) {
    node->block->fields.y =
        ((row * 17) - (dialog->height / 2) + 122);
}

/* Position and size the highlight bar and restyle the word's glyphs in the text row. */
void card_dev_position_dialog_selection_marker(CardDevDialogDisplay *dialog, s32 byte_offset, s32 glyph_count, s32 row,
                                               s32 first_glyph) {
    u32 column_tripled;
    ColorCommand *highlight_command;
    CardChoiceDisplayNode *record;

    column_tripled = byte_offset * 3;
    record = dialog->entries[5];
    highlight_command = &dialog->choice_highlight;
    store_first_coord(record, dialog, column_tripled);
    store_second_coord(record, dialog, row);
    card_dev_build_choice_highlight_packet(dialog, highlight_command, glyph_count);
    record->draw_commands = highlight_command;
    card_dev_highlight_dialog_text_range(dialog->entries[row]->draw_commands, first_glyph, glyph_count);
}
