/* Card-grid entry positioning and selected-row updates. */
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/message.h"
#include "frontend/card/message_display.h"
#include "frontend/card/server_menu.h"

/* Sets the linked record X halfword to twice column_tripled minus half the object width plus 0xA2. */
static __inline__ void store_first_coord(
    CardChoiceDisplayNode *node,
    CardDevDialogDisplay *dialog,
    u32 column_tripled
    ) {
    node->block->fields.x =
        (column_tripled << 1) - (dialog->width / 2) + 0xA2;
}

/* Sets the linked record Y halfword to row times 0x11 minus half the object height plus 0x7A. */
static __inline__ void store_second_coord(CardChoiceDisplayNode *node, CardDevDialogDisplay *dialog, s32 row)
{
    node->block->fields.y =
        ((row * 0x11) - (dialog->height / 2) + 0x7A);
}

/* Positions the object's record and updates the selected row. */
void configure_card_grid_entry(CardDevDialogDisplay *dialog, s32 column, s32 mode, s32 row, s32 value)
{
    u32 column_tripled;
    ColorCommand *position;
    CardChoiceDisplayNode *record;

    column_tripled = column * 3;
    record = dialog->entries[5];
    position = &dialog->command_buffer[22].color;
    store_first_coord(record, dialog, column_tripled);
    store_second_coord(record, dialog, row);
    init_menu_row_entry(dialog, position, mode);
    record->draw_commands = position;
    card_dev_mark_row_entry_range(dialog->entries[row]->draw_commands, value, mode);
}
