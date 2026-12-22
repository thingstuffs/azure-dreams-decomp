#include "common.h"
#include "frontend/card.h"
#include "slus/display_commands.h"

/* Set entry fields for the given row and return the next entry address. */
ColorCommand *init_menu_row_entry(CardDevDialogDisplay *unused_dialog, ColorCommand *command, s32 row_index) {
    command->code = 0x28;
    command->width = (row_index * 0xC) + 4;
    command->height = 0x15;
    command->color = 0x800000;
    command->flags |= 0x80;
    return command + 1;
}
