#include "common.h"
#include "m2c_compat.h"
#include "frontend/card.h"
#include "slus/display_commands.h"

/* Set entry fields for the given row and return the next entry address. */
void *init_menu_row_entry(void *context, void *entry_arg, s32 row_index) {
    ColorCommand *entry = entry_arg;

    entry->code = 0x28;
    entry->width = (row_index * 0xC) + 4;
    entry->height = 0x15;
    entry->color = 0x800000;
    entry->flags = (u8) (entry->flags | 0x80);
    return entry + 1;
}
