#include "common.h"
#include "shared/resident_resources.h"
#include "frontend/libcard/interfaces.h"
#include "frontend/libcard.h"
#include "slus.h"


/* Give the command panel's heading, marker and three command rows their draw commands. */
void card_boot_bind_command_panel_resources(CardCommandPanelBody *panel)
{

    void *shared_data;
    void *primary_table;
    void *secondary_table;
    void *kind_value;
    s32 slot_index;

    kind_value = get_menu_count_template(3);
    slot_index = 0;
    primary_table = cached_selection_row_left_template;
    secondary_table = cached_selection_row_middle_template;
    shared_data = &panel->highlight_packets;
    panel->entries[CARD_COMMAND_HEADING]->draw_commands = kind_value;
    panel->entries[CARD_COMMAND_MARKER]->draw_commands = menu_cursor_template;
    do {
        panel->entries[CARD_COMMAND_LEFT + slot_index]->draw_commands = primary_table;
        panel->entries[CARD_COMMAND_RIGHT + slot_index]->draw_commands = secondary_table;
        panel->entries[CARD_COMMAND_HIGHLIGHT + slot_index]->draw_commands = shared_data;
        panel->entries[CARD_COMMAND_LABELS + slot_index]->draw_commands = panel->label_text[slot_index];
        slot_index++;
    } while (slot_index < 3);
}
