#include "common.h"
#include "frontend/card.h"
/* Show one of the card background's two graphics according to its selection flag; do nothing when there is no flag
 * pointer. */
void card_dev_select_background_draw_commands(CardBackgroundBody *background) {
    s32 *flag_ptr = background->selection_flag;
    if (flag_ptr != NULL) {
        s32 flag = *flag_ptr;
        if (flag != 0) {
            CommandSlot *selected_commands = background->selected_packets;
            background->entries[CARD_BG_ALTERNATE].display.draw_commands = NULL;
            background->entries[CARD_BG_SELECTED].display.draw_commands = selected_commands;
            return;
        }
        background->entries[CARD_BG_ALTERNATE].display.draw_commands = background->alternate_packets;
        background->entries[CARD_BG_SELECTED].display.draw_commands = NULL;
    }
}
