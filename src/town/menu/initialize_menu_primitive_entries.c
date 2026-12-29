#include "frontend/card/slot_details.h"
#include "common.h"
#include "frontend/card/menu_defaults.h"

/* Links menu entries to their primitive storage and copies the default primitive and shared settings. */
void initialize_menu_primitive_entries(CardDevSlotDetails *panel, s32 count) {
    s32 i;
    for (i = 0; i < count; i++) {
        panel->entries[i] = &panel->nodes[i];
        panel->blocks[i].words[0] = menu_primitive_defaults[0];
        panel->blocks[i].words[1] = menu_primitive_defaults[1];
        panel->blocks[i].words[2] = menu_primitive_defaults[2];
        panel->blocks[i].words[3] = menu_primitive_defaults[3];
        panel->nodes[i].display.block = &panel->blocks[i];
        panel->nodes[i].settings = panel->settings;
    }
    panel->settings[0] = menu_settings_defaults[0];
    panel->settings[1] = menu_settings_defaults[1];
    panel->settings[2] = menu_settings_defaults[2];
}
