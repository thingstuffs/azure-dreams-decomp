#include "common.h"
#include "shared/widget_views.h"
#include "m2c_compat.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Initialize the panel and position its elements in three rows. */
void card_boot_layout_command_panel(CardCommandPanelBody *panel) {
    s32 lower_x;
    s32 left_x;
    s32 right_x;
    s32 middle_x;
    s32 row_y;
    s32 lower_y;
    s32 row_index;

    panel->animation_frames = 1;
    panel->animation_tick = 1;
    card_boot_format_command_panel_labels(panel);
    card_boot_set_centered_rectangle(panel->highlight_packets, 0x36, 0x10);
    card_boot_bind_command_panel_resources(panel);
    row_index = 0;
    lower_x = 0x8E;
    left_x = 9;
    right_x = 0x42;
    middle_x = 0x24;
    row_y = 0xA;
    lower_y = 0x82;
    panel->entries[CARD_COMMAND_HEADING]->block->fields.y = 0x1A;
    do {
        panel->entries[CARD_COMMAND_LABELS + row_index]->block->fields.x = lower_x;
        panel->entries[CARD_COMMAND_LABELS + row_index]->block->fields.y = lower_y;
        panel->entries[CARD_COMMAND_LEFT + row_index]->block->fields.x = left_x;
        panel->entries[CARD_COMMAND_LEFT + row_index]->block->fields.y = row_y;
        panel->entries[CARD_COMMAND_RIGHT + row_index]->block->fields.x = right_x;
        panel->entries[CARD_COMMAND_RIGHT + row_index]->block->fields.y = row_y;
        panel->entries[CARD_COMMAND_HIGHLIGHT + row_index]->block->fields.x = middle_x;
        lower_y += 0x10;
        panel->entries[CARD_COMMAND_HIGHLIGHT + row_index]->block->fields.y = row_y;
        row_y += 0x10;
        row_index += 1;
    } while (row_index < 3);
    card_boot_reset_command_panel_highlight(panel);
}
