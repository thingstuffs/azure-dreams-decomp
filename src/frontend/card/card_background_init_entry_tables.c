#include "common.h"
#include "frontend/card/menu_defaults.h"
#include "frontend/card.h"

/* Initialize entry pointers, per-entry defaults, and shared data. */
void card_background_init_entry_tables(CardBackgroundBody *background, s32 entry_count) {
    s32 entry_index;

    for (entry_index = 0; entry_index < entry_count; entry_index++) {
        background->entry_table[entry_index] = &background->entries[entry_index];
        background->display_blocks[entry_index].words[0] = menu_primitive_defaults[0];
        background->display_blocks[entry_index].words[1] = menu_primitive_defaults[1];
        background->display_blocks[entry_index].words[2] = menu_primitive_defaults[2];
        background->display_blocks[entry_index].words[3] = menu_primitive_defaults[3];
        background->entries[entry_index].display.block = &background->display_blocks[entry_index];
        background->entries[entry_index].settings = background->entry_vector;
    }
    background->entry_vector[0] = menu_settings_defaults[0];
    background->entry_vector[1] = menu_settings_defaults[1];
    background->entry_vector[2] = menu_settings_defaults[2];
}
