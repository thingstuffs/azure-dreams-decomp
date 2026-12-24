#include "common.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card.h"

/* Initialize entry pointers, per-entry defaults, and shared data. */
void card_background_init_entry_tables(CardBackgroundBody *background, s32 entry_count) {
    s32 entry_index;

    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        background->entry_table[entry_index] = &background->entries[entry_index];
        background->primitives[entry_index].words[0] = menu_primitive_defaults[0];
        background->primitives[entry_index].words[1] = menu_primitive_defaults[1];
        background->primitives[entry_index].words[2] = menu_primitive_defaults[2];
        background->primitives[entry_index].words[3] = menu_primitive_defaults[3];
        background->entries[entry_index].display.block = &background->primitives[entry_index];
        background->entries[entry_index].settings = background->settings;
    }
    background->settings[0] = menu_settings_defaults[0];
    background->settings[1] = menu_settings_defaults[1];
    background->settings[2] = menu_settings_defaults[2];
}
