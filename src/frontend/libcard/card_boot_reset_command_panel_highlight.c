#include "common.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Initialize three entries in each of the four object groups. */
void card_boot_reset_command_panel_highlight(CardCommandPanelBody *panel) {
    s32 i;

    for (i = 0; i < 3; i++) {
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.x = 0x24;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.r = 0x68;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.g = 0x68;
        panel->entries[CARD_COMMAND_HIGHLIGHT + i]->block->fields.color.c.b = 0x60;
        panel->entries[CARD_COMMAND_LEFT + i]->block->fields.x = 9;
        panel->entries[CARD_COMMAND_RIGHT + i]->block->fields.x = 0x42;
        panel->entries[CARD_COMMAND_LABELS + i]->block->fields.x = 0x8F;
    }
}
