/* Build home spawn lists from the selection or script flags and place the spawns using offsets for the player's home
 * rank. */
#include "script_symbols.h"
#include "town/scene/player_home/spawn_lists_and_rank_offsets.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Builds the home's spawn list. If an entry is selected, marks it and every always-marked entry, each only if its
 * script flag is set. Entry 8 is marked too if entry 1 was marked as an always-marked one, otherwise entry 9. */
TownSpawnEntry *build_home_spawn_list_by_flags(s32 selected_index) {
    s32 entry_index;
    s32 first_marked;
    TownSpawnEntry *output_base;
    TownIndexedValueRecord *record;
    TownSpawnEntry *entry;

    first_marked = 0;
    output_base = town_selected_entry_output;
    if (selected_index != 0) {
        for (entry_index = 1; entry_index < 8; entry_index++) {
            record = &town_selection_records[entry_index];
            entry = &output_base[entry_index];
            if (get_script_flag_mask(record->flag) != 0) {
                if (record->always_mark != 0) {
                    entry->bitmap_bit = F_sbs01_pad11;
                    if (entry_index == 1) {
                        first_marked = 1;
                    }
                } else if (selected_index == entry_index) {
                    entry->bitmap_bit = F_sbs01_pad11;
                }
            }
        }
    }

    fill_records_from_selection_kinds(output_base, home_entry_list_kind_entries);
    copy_spawn_offsets_of_home_rank(output_base, home_entry_list_mode_spawn_offsets);
    if (first_marked != 0) {
        output_base[HOME_SPAWN_FIRST_COMPANION].bitmap_bit = F_sbs01_pad11;
        copy_spawn_offsets_of_home_rank(&output_base[HOME_SPAWN_FIRST_COMPANION], home_entry_one_marked_spawn_offsets);
    } else {
        output_base[HOME_SPAWN_OTHER_COMPANION].bitmap_bit = F_sbs01_pad11;
        copy_spawn_offsets_of_home_rank(&output_base[HOME_SPAWN_OTHER_COMPANION], home_alternate_mode_spawn_offsets);
    }
    copy_spawn_offsets_of_home_rank(&output_base[HOME_SPAWN_LARGE_BLOCK], home_large_block_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&output_base[HOME_SPAWN_SHARED], home_shared_mode_spawn_offsets);
    return output_base;
}

/* Places the home's spawn entries by home rank and selection; the selected one and entry 8 (selection 1) or 9 get
 * bitmap bit 0x400. */
TownSpawnEntry *build_home_spawn_list_for_selection(s32 entry_index) {
    TownSpawnEntry *entries = town_selected_entry_output;

    if (entry_index != 0) {
        entries[entry_index].bitmap_bit = F_sbs01_pad11;
    }

    fill_records_from_selection_kinds(entries, home_entry_list_kind_entries);
    copy_spawn_offsets_of_home_rank(entries, home_entry_list_mode_spawn_offsets);

    if (entry_index == 1) {
        entries[HOME_SPAWN_FIRST_COMPANION].bitmap_bit = F_sbs01_pad11;
        copy_spawn_offsets_of_home_rank(&entries[HOME_SPAWN_FIRST_COMPANION], home_entry_one_marked_spawn_offsets);
    } else {
        entries[HOME_SPAWN_OTHER_COMPANION].bitmap_bit = F_sbs01_pad11;
        copy_spawn_offsets_of_home_rank(&entries[HOME_SPAWN_OTHER_COMPANION], home_alternate_mode_spawn_offsets);
    }

    copy_spawn_offsets_of_home_rank(&entries[HOME_SPAWN_LARGE_BLOCK], home_large_block_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&entries[HOME_SPAWN_SHARED], home_shared_mode_spawn_offsets);
    return entries;
}

/* Builds the home spawn list for the selected entry: sets the first spawn's callback ID from it, places the spawns
 * and returns the list. */
TownSpawnEntry *build_home_selected_callback_spawns(s32 entry_index) {
    TownSpawnEntry *buffer = home_selected_record_output;

    buffer->callback.word = town_selection_records[entry_index].callback_id;
    fill_records_from_selection_kinds(buffer, home_selected_record_kind_entries);
    copy_spawn_offsets_of_home_rank(&buffer[1], home_alternate_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&buffer[2], home_shared_mode_spawn_offsets);
    return buffer;
}

/* Fills four home spawn entries with the offsets for the player's home rank and returns the first. */
TownSpawnEntry *build_four_home_spawn_offsets(void) {
    copy_spawn_offsets_of_home_rank(home_four_record_output, home_large_block_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&home_four_record_output[1], home_four_record_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&home_four_record_output[2], home_alternate_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&home_four_record_output[3], home_shared_mode_spawn_offsets);
    return home_four_record_output;
}

/* Fill two home spawn entries with the alternate and shared offsets for the player's home rank and return the list. */
TownSpawnEntry *build_two_home_spawn_offsets(void) {
    copy_spawn_offsets_of_home_rank(town_callback_output, home_alternate_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&town_callback_output[1], home_shared_mode_spawn_offsets);
    return town_callback_output;
}

/* Set the three home spawn offsets from the large block, alternate and shared tables for the current home rank and
 * return the list. */
TownSpawnEntry *build_three_home_spawn_offsets(void) {
    copy_spawn_offsets_of_home_rank(home_three_record_output, home_large_block_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&home_three_record_output[1], home_alternate_mode_spawn_offsets);
    copy_spawn_offsets_of_home_rank(&home_three_record_output[2], home_shared_mode_spawn_offsets);
    return home_three_record_output;
}
