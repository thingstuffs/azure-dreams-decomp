#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Reset the horizontal positions and highlight colours of the three command rows. */
void card_boot_reset_command_panel_highlight(CardCommandPanelBody *panel) {
    s32 i;

    for (i = 0; i < CARD_COMMAND_ROWS; i++) {
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.x = 0x24;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.r = MENU_ROW_IDLE_RED_GREEN;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.g = MENU_ROW_IDLE_RED_GREEN;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.b = MENU_ROW_IDLE_BLUE;
        panel->entries[CARD_COMMAND_LEFT + i]->block->fields.x = 9;
        panel->entries[CARD_COMMAND_RIGHT + i]->block->fields.x = 0x42;
        panel->entries[CARD_COMMAND_LABELS + i]->block->fields.x = 0x8F;
    }
}
