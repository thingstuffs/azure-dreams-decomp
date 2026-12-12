#include "common.h"
#include "m2c_compat.h"
#include "frontend/card.h"
#include "frontend/card/command_panel.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"


/* Initializes an object's value and four sets of shared and per-entry pointers. */
void card_dev_init_row_tables(CardDevCommandPanel *panel) {
    s32 slot_index;
    void *shared_data_a;
    void *shared_data_b;
    void *object_data;

    panel->entries[CARD_OPTION_MARKER]->payload.word = func_80056F14(4);
    panel->entries[CARD_OPTION_RESOURCE]->payload.data = &card_dev_command_panel_sprite_commands;
    slot_index = 0;
    shared_data_a = &card_dev_row_left_sprite_commands;
    shared_data_b = &card_dev_row_right_sprite_commands;
    object_data = panel->highlight_packets;
    for (; slot_index < 4; slot_index++) {
        panel->entries[CARD_OPTION_LEFT + slot_index]->payload.data = shared_data_a;
        panel->entries[CARD_OPTION_RIGHT + slot_index]->payload.data = shared_data_b;
        panel->entries[CARD_OPTION_MIDDLE + slot_index]->payload.data = object_data;
        panel->entries[CARD_OPTION_LOWER + slot_index]->payload.data = panel->labels[slot_index];
    }
}
