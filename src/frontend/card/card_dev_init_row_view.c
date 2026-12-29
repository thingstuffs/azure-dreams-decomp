#include "common.h"
#include "frontend/card/slot_marker.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card.h"

/* Initialize an entry from defaults and set its row position. */
void card_dev_init_row_view(CardDevMenuEntry *entry, MenuDisplayBlock *placement, s32 *settings, s32 row_index) {
    s32 rotation_xy;

    placement->words[0] = menu_primitive_defaults[0];
    rotation_xy = menu_settings_defaults[0];
    placement->words[1] = menu_primitive_defaults[1];
    placement->words[2] = menu_primitive_defaults[2];
    placement->words[3] = menu_primitive_defaults[3];
    settings[0] = rotation_xy;
    settings[1] = menu_settings_defaults[1];
    settings[2] = menu_settings_defaults[2];
    entry->display.block = placement;
    entry->settings = settings;
    entry->display.draw_commands = 0;
    entry->display.block->fields.x = -0xA0;
    entry->display.block->fields.y = (row_index * 0x18) - 0x78;
    entry->display.block->fields.depth = 0x200;
    entry->display.block->fields.order = MENU_DISPLAY_ORDER_DEFAULT;
}
