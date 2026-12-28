#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

/* Callback function addresses outside this overlay's own window (0x8000D000-
   0x80022000); they belong to code loaded elsewhere and are only ever stored
   as raw pointers here, never called, so bind them as absolute symbols
   (established .set idiom) rather than declaring undefined func_ externs. */

/* Places the first two entries of the slot menu side by side and gives each its draw commands. */
void card_dev_layout_choice_pair_sprites(CardDevSlotMenu *menu) {
    CardMenuDisplayNode *firstChild;

    firstChild = &menu->entry_table[0]->display;
    firstChild->block->fields.x = 0x40;
    firstChild->block->fields.y = 0x20;
    firstChild->draw_commands = &card_dev_slot_menu_entry_0_display_payload;
    firstChild = &menu->entry_table[1]->display;
    firstChild->block->fields.x = 0xC0;
    firstChild->block->fields.y = 0x20;
    firstChild->draw_commands = &card_dev_slot_menu_entry_1_display_payload;
}
