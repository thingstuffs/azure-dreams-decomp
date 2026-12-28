#include "common.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card/command_panel.h"

/* Link each card options menu entry to its block, primitive words and the panel's shared settings, and load the
 * default primitive words and settings. */
void card_dev_init_options_menu_entries(CardDevCommandPanel *panel, s32 entry_count)
{
    s32 i;

    for (i = 0; i < entry_count; i++) {
        panel->entries[i] = &panel->entry_blocks[i].display;
        panel->primitives[i].words[0] = menu_primitive_defaults[0];
        panel->primitives[i].words[1] = menu_primitive_defaults[1];
        panel->primitives[i].words[2] = menu_primitive_defaults[2];
        panel->primitives[i].words[3] = menu_primitive_defaults[3];
        panel->entry_blocks[i].display.block = &panel->primitives[i];
        panel->entry_blocks[i].settings = panel->settings;
    }
    panel->settings[0] = menu_settings_defaults[0];
    panel->settings[1] = menu_settings_defaults[1];
    panel->settings[2] = menu_settings_defaults[2];
}
