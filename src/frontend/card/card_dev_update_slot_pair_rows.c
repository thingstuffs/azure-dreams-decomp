#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"


/* Refreshes both rows for the current selection: copies the values mapped to them into the display entries and
 * updates their cursors. */
void card_dev_refresh_slot_pair_display(CardDevSlotMenu *panel) {
    s32 slot;
    u8 (*slot_map)[2];
    s32 *values;
    u8 mapped_slot;
    CardDevMenuEntry *entry;
    s32 *value_dst;
    CardDevMenuEntry **slot_entries;
    s32 map_index;

    slot = 0;
    slot_map = card_dev_slot_pair_row_mapping;
    values = card_dev_paired_choice_data.tints;
    while (slot < 2) {
        mapped_slot = slot_map[panel->selection][slot];
        entry = panel->entry_table[mapped_slot + 2];
        if (entry->display.draw_commands != 0) {
            initialize_scaled_entry_cursor_8004DDBC(&panel->cursors[mapped_slot],
                          card_dev_paired_choice_data.entries[slot], &entry->display.draw_commands);
        }
        mapped_slot = slot_map[panel->selection][slot];
        panel->entry_table[slot]->display.block->words[0] =
            values[mapped_slot];

        slot_entries = &panel->entry_table[slot];
        map_index = panel->selection;
        mapped_slot = slot_map[map_index][slot];
        value_dst = &slot_entries[2]->display.block->words[0];
        *value_dst = values[mapped_slot];
        slot++;
    }
}
