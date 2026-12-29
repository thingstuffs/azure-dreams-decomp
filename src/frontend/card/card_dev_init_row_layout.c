#include "frontend/card/command_panel.h"
#include "common.h"
#include "frontend/card.h"










/* Set the four rows' horizontal positions and tint their highlights. */
void card_dev_init_row_layout(CardDevCommandPanel *panel, s32 unused_row_y, s32 unused_lower_y, s32 unused_row) {
    s32 slot_index;


    for (slot_index = 0; slot_index < CARD_OPTION_COUNT; slot_index++) {
        panel->entries[CARD_OPTION_HIGHLIGHT + slot_index]->block->fields.x = 0x24;
        panel->entries[CARD_OPTION_HIGHLIGHT + slot_index]->block->fields.color.c.r = MENU_ROW_IDLE_RED_GREEN;
        panel->entries[CARD_OPTION_HIGHLIGHT + slot_index]->block->fields.color.c.g = MENU_ROW_IDLE_RED_GREEN;
        panel->entries[CARD_OPTION_HIGHLIGHT + slot_index]->block->fields.color.c.b = MENU_ROW_IDLE_BLUE;
        panel->entries[CARD_OPTION_LEFT + slot_index]->block->fields.x = 9;
        panel->entries[CARD_OPTION_RIGHT + slot_index]->block->fields.x = 0x42;
        panel->entries[CARD_OPTION_LABELS + slot_index]->block->fields.x = 0x8F;
    }
}
