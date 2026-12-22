#include "common.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card/menu_default_words.h"
#include "frontend/card.h"

/* Initialize entry pointers, per-entry defaults, and shared data. */
void card_background_init_entry_tables(CardBackgroundBody *background, s32 entry_count) {
    s32 entry_index;
    s32 *defaults;
    s32 pad[2];

    entry_index = 0;
    if (entry_count > 0) {
        defaults = menu_primitive_defaults;
        do {
            background->entry_table[entry_index] = &background->entries[entry_index];
            background->primitives[entry_index].words[0] = defaults[0];
            background->primitives[entry_index].words[1] = defaults[1];
            background->primitives[entry_index].words[2] = defaults[2];
            background->primitives[entry_index].words[3] = defaults[3];
            background->entries[entry_index].display.block = &background->primitives[entry_index];
            background->entries[entry_index].settings = background->settings;
            entry_index++;
        } while (entry_index < entry_count);
    }
    background->settings[0] = menu_settings_defaults[0];
    background->settings[1] = D_8002D6A4[0];
    background->settings[2] = D_8002D6A8[0];
}
