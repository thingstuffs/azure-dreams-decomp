#include "frontend/card/server_menu.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/libcard/save_heading.h"
#include "frontend/libcard/save_heading.h"
#include "frontend/libcard/save_heading.h"
#include "main/data.h"

/* Gives the card panel's four entries their draw commands: the left and right row sprites, the first payload and the
 * heading glyphs. */
void card_dev_bind_row_draw_commands(CardDevMenu4 *panel) {
    panel->prefix.entries[SAVE_HEADING_LEFT]->display.draw_commands = &card_dev_row_left_sprite_commands;
    panel->prefix.entries[SAVE_HEADING_RIGHT]->display.draw_commands = &card_dev_row_right_sprite_commands;
    panel->prefix.entries[2]->display.draw_commands = panel->prefix.first_payload;
    panel->prefix.entries[SAVE_HEADING_TITLE]->display.draw_commands = panel->prefix.heading_glyphs;
}
