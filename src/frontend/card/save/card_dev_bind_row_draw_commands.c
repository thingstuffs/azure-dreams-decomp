#include "frontend/card/server_menu.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"

/* Gives the card panel's four entries their draw commands: the left and right row sprites, the first payload and the
 * label payload. */
void card_dev_bind_row_draw_commands(CardDevMenu4 *panel) {
    panel->entries[0]->display.draw_commands = &card_dev_row_left_sprite_commands;
    panel->entries[1]->display.draw_commands = &card_dev_row_right_sprite_commands;
    panel->entries[2]->display.draw_commands = panel->first_payload;
    panel->entries[3]->display.draw_commands = panel->label_payload;
}
