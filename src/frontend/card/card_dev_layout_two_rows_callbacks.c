#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

/* Places the first two entries of the slot menu side by side and gives each its draw commands. */
void card_dev_layout_choice_pair_sprites(CardDevSlotMenu *menu) {
    CardMenuDisplayNode *label_display;

    label_display = &menu->entry_table[0]->display;
    label_display->block->fields.x = 0x40;
    label_display->block->fields.y = 0x20;
    label_display->draw_commands = &card_dev_slot_menu_entry_0_display_payload;
    label_display = &menu->entry_table[1]->display;
    label_display->block->fields.x = 0xC0;
    label_display->block->fields.y = 0x20;
    label_display->draw_commands = &card_dev_slot_menu_entry_1_display_payload;
}
