#include "common.h"
#include "frontend/card.h"
/* Point the object's two handler slots at one of two sub-blocks, chosen by a flag word. */
void card_dev_select_sub_block(CardBackgroundBody *background) {
    s32 *flag_ptr = background->selection_flag;
    if (flag_ptr != NULL) {
        s32 flag = *flag_ptr;
        if (flag != 0) {
            EllipseGlowCommands *alt_block = &background->selected_packets.commands;
            background->entries[5].display.payload.data = NULL;
            background->entries[6].display.payload.data = alt_block;
            return;
        }
        background->entries[5].display.payload.data = &background->alternate_packets.commands;
        background->entries[6].display.payload.data = NULL;
    }
}
