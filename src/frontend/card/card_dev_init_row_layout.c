#include "frontend/card/command_panel.h"
#include "common.h"
#include "m2c_compat.h"
#include "frontend/card.h"










/* Initializes values in four groups of four linked records. */
void card_dev_init_row_layout(CardDevCommandPanel *panel, s32 unused_row_y, s32 unused_lower_y, s32 unused_row) {
    s32 slot_index;


    for (slot_index = 0; slot_index < 4; slot_index++) {
        panel->entries[CARD_OPTION_MIDDLE + slot_index]->block->fields.x = 0x24;
        panel->entries[CARD_OPTION_MIDDLE + slot_index]->block->color.r = 0x68;
        panel->entries[CARD_OPTION_MIDDLE + slot_index]->block->color.g = 0x68;
        panel->entries[CARD_OPTION_MIDDLE + slot_index]->block->color.b = 0x60;
        panel->entries[CARD_OPTION_LEFT + slot_index]->block->fields.x = 9;
        panel->entries[CARD_OPTION_RIGHT + slot_index]->block->fields.x = 0x42;
        panel->entries[CARD_OPTION_LOWER + slot_index]->block->fields.x = 0x8F;
    }
}
