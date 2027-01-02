#include "common.h"
#include "frontend/card.h"
#include "slus/display_commands.h"

/* Build a highlight bar 12 units per character plus 4 wide and return the next command slot. */
ColorCommand *card_dev_build_choice_highlight_packet(CardDevDialogDisplay *unused_dialog, ColorCommand *command,
                                                     s32 glyph_count) {
    command->code = GPU_POLY_F4;
    command->width = (glyph_count * 12) + 4;
    command->height = 21;
    command->color = 0x800000;
    command->flags |= DISPLAY_LAST;
    return command + 1;
}
