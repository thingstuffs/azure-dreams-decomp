#include "common.h"
#include "frontend/card.h"
#include "frontend/card/command_panel.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

/* Bind the heading and marker commands, then give each row shared sprites and highlight packets and its own label. */
void card_dev_init_row_tables(CardDevCommandPanel *panel) {
    s32 slot_index;
    void *left_commands;
    void *right_commands;
    void *highlight_packets;

    panel->entries[CARD_OPTION_HEADING]->draw_commands = card_server_get_menu_count_template(CARD_OPTION_COUNT);
    panel->entries[CARD_OPTION_MARKER]->draw_commands = card_dev_command_panel_sprite_commands;
    slot_index = 0;
    left_commands = &card_dev_row_left_sprite_commands;
    right_commands = &card_dev_row_right_sprite_commands;
    highlight_packets = panel->highlight_packets;
    for (; slot_index < CARD_OPTION_COUNT; slot_index++) {
        panel->entries[CARD_OPTION_LEFT + slot_index]->draw_commands = left_commands;
        panel->entries[CARD_OPTION_RIGHT + slot_index]->draw_commands = right_commands;
        panel->entries[CARD_OPTION_HIGHLIGHT + slot_index]->draw_commands = highlight_packets;
        panel->entries[CARD_OPTION_LABELS + slot_index]->draw_commands = panel->labels[slot_index];
    }
}
