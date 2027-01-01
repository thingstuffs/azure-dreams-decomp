#include "common.h"
#include "shared/widget_views.h"

#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Initialize the panel and position its elements in three rows. */
void card_boot_layout_command_panel(CardCommandPanelBody *panel) {
    s32 lower_x;
    s32 left_x;
    s32 right_x;
    s32 middle_x;
    s32 row_index;

    panel->transition_frames = 1;
    panel->transition_tick = 1;
    card_boot_format_command_panel_labels(panel);
    card_boot_set_centered_rectangle(&panel->highlight_packets, 54, 16);
    card_boot_bind_command_panel_resources(panel);
    row_index = 0;
    lower_x = 142;
    left_x = 9;
    right_x = 66;
    middle_x = 36;
    panel->entries[CARD_COMMAND_HEADING]->block->fields.y = 26;
    do {
        panel->entries[CARD_COMMAND_LABELS + row_index]->block->fields.x = lower_x;
        panel->entries[CARD_COMMAND_LABELS + row_index]->block->fields.y = 130 + row_index * 16;
        panel->entries[CARD_COMMAND_LEFT + row_index]->block->fields.x = left_x;
        panel->entries[CARD_COMMAND_LEFT + row_index]->block->fields.y = 10 + row_index * 16;
        panel->entries[CARD_COMMAND_RIGHT + row_index]->block->fields.x = right_x;
        panel->entries[CARD_COMMAND_RIGHT + row_index]->block->fields.y = 10 + row_index * 16;
        panel->entries[CARD_COMMAND_HIGHLIGHT + row_index]->block->fields.x = middle_x;
        panel->entries[CARD_COMMAND_HIGHLIGHT + row_index]->block->fields.y = 10 + row_index * 16;
        row_index += 1;
    } while (row_index < CARD_COMMAND_ROWS);
    card_boot_reset_command_panel_highlight(panel);
}
