#include "frontend/libcard.h"
#include "frontend/card/command_panel.h"
#include "common.h"
#include "shared/widget_views.h"
#include "frontend/card.h"

/* Initialize the panel and position four rows of display elements. */
void card_dev_init_row_panel(CardDevCommandPanel *panel) {
    s32 lower_x;
    s32 left_x;
    s32 right_x;
    s32 middle_x;
    s32 row_y;
    s32 lower_y;
    s32 row;

    panel->transition_frames = 1;
    panel->transition_tick = 1;
    card_dev_bind_row_labels(panel);
    card_dev_set_centered_rectangle(panel->highlight_packets, 0x36, 0x10);
    card_dev_init_row_tables(panel);
    row = 0;
    lower_x = 142;
    left_x = 9;
    right_x = 66;
    middle_x = 36;
    row_y = 10;
    lower_y = 130;
    panel->entries[CARD_OPTION_HEADING]->block->fields.y = 34;
    for (; row < CARD_OPTION_COUNT; row++) {
        panel->entries[CARD_OPTION_LABELS + row]->block->fields.x = lower_x;
        panel->entries[CARD_OPTION_LABELS + row]->block->fields.y = lower_y;
        panel->entries[CARD_OPTION_LEFT + row]->block->fields.x = left_x;
        panel->entries[CARD_OPTION_LEFT + row]->block->fields.y = row_y;
        panel->entries[CARD_OPTION_RIGHT + row]->block->fields.x = right_x;
        panel->entries[CARD_OPTION_RIGHT + row]->block->fields.y = row_y;
        panel->entries[CARD_OPTION_HIGHLIGHT + row]->block->fields.x = middle_x;
        lower_y += 16;
        panel->entries[CARD_OPTION_HIGHLIGHT + row]->block->fields.y = row_y;
        row_y += 16;
    }
    card_dev_init_row_layout(panel, row_y, lower_y, row);
}
