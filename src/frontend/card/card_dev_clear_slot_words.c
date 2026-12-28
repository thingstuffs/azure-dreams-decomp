#include "frontend/card/slot_details.h"
#include "common.h"
#include "frontend/card/server_imports.h"

/* Releases and clears the three text words, then clears the detail and icon words. */
void card_dev_release_slot_detail_texts(CardDevSlotDetails *details)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        func_80051FBC(details->entries[4 + i]->display.draw_commands);
        details->entries[4 + i]->display.draw_commands = 0;
    }
    for (i = 0; i < 4; i++) {
        details->entries[7 + i]->display.draw_commands = 0;
    }
    for (i = 0; i < 10; i++) {
        details->entries[11 + i]->display.draw_commands = 0;
    }
}
