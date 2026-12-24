#include "frontend/card/server_menu.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

/* Populate the indirect output pointers with shared data and embedded records. */
void card_dev_init_output_pointers(CardDevMenu4 *panel) {
    panel->entries[0]->display.draw_commands = &card_dev_row_left_sprite_commands;
    panel->entries[1]->display.draw_commands = &card_dev_row_right_sprite_commands;
    panel->entries[2]->display.draw_commands = panel->first_payload;
    panel->entries[3]->display.draw_commands = panel->label_payload;
}
