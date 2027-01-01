#include "common.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card/server_menu.h"

/* Devkit-server build of init_menu_entry_pointers: link each entry to its block and primitive words, copy the
 * primitive and settings defaults. */
void card_dev_init_sme_menu_entries(CardDevMenu4 *menu, s32 entry_count) {
    s32 i;

    for (i = 0; i < entry_count; i++) {
        menu->prefix.entries[i] = &menu->entry_blocks[i];
        menu->primitives[i].words[0] = menu_primitive_defaults[0];
        menu->primitives[i].words[1] = menu_primitive_defaults[1];
        menu->primitives[i].words[2] = menu_primitive_defaults[2];
        menu->primitives[i].words[3] = menu_primitive_defaults[3];
        menu->entry_blocks[i].display.block = &menu->primitives[i];
        menu->entry_blocks[i].settings = menu->prefix.settings;
    }
    menu->prefix.settings[0] = menu_settings_defaults[0];
    menu->prefix.settings[1] = menu_settings_defaults[1];
    menu->prefix.settings[2] = menu_settings_defaults[2];
}
