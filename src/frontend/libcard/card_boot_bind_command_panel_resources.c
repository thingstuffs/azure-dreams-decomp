#include "common.h"
#include "shared/resident_resources.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "slus.h"


/* Give the command panel's heading, marker and three command rows their draw commands. */
void card_boot_bind_command_panel_resources(CardCommandPanelBody *panel)
{

    void *highlight_packets;
    void *left_commands;
    void *right_commands;
    void *heading_commands;
    s32 slot_index;

    heading_commands = get_menu_count_template(CARD_COMMAND_ROWS);
    slot_index = 0;
    left_commands = cached_selection_row_left_template;
    right_commands = cached_selection_row_middle_template;
    highlight_packets = &panel->highlight_packets;
    panel->entries[CARD_COMMAND_HEADING]->draw_commands = heading_commands;
    panel->entries[CARD_COMMAND_MARKER]->draw_commands = menu_cursor_template;
    do {
        panel->entries[CARD_COMMAND_LEFT + slot_index]->draw_commands = left_commands;
        panel->entries[CARD_COMMAND_RIGHT + slot_index]->draw_commands = right_commands;
        panel->entries[CARD_COMMAND_HIGHLIGHT + slot_index]->draw_commands = highlight_packets;
        panel->entries[CARD_COMMAND_LABELS + slot_index]->draw_commands = panel->label_text[slot_index];
        slot_index++;
    } while (slot_index < CARD_COMMAND_ROWS);
}
