#include "common.h"
#include "frontend/card.h"
#include "slus/display_commands.h"

/* Build a highlight bar 12 units per character plus 4 wide and return the next command slot. */
ColorCommand *init_menu_row_entry(CardDevDialogDisplay *unused_dialog, ColorCommand *command, s32 glyph_count) {
    command->code = GPU_POLY_F4;
    command->width = (glyph_count * 0xC) + 4;
    command->height = 0x15;
    command->color = 0x800000;
    command->flags |= DISPLAY_LAST;
    return command + 1;
}
