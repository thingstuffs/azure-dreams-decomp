/* Build selected entry output.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - PR:town/ll34_3e5000_80016000:80017ADC, PR:town/ll34_3e5000_80016000:80017AE8, PR:town/ll34_3e5000_80016000:80017AF4, PR:town/ll34_3e5000_80016000:80017B00, PR:town/ll34_3e5000_80016000:80017B0C, PR:town/ll34_3e5000_80016000:80017B18.
 */
#include "town/scene/build_selected_entry_output_g01237.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Sets entry flags from record state and selection, then prepares the output buffer. */
TownSpawnEntry *build_selected_entry_output(s32 selected_index) {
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
                if (record->condition != 0) {
                    entry->bitmap_bit = 0x400;
                    if (entry_index == 1) {
                        first_marked = 1;
                    }
                } else if (selected_index == entry_index) {
                    entry->bitmap_bit = 0x400;
                }
            }
        }
    }

    fill_records_from_selection_kinds(output_base, home_entry_list_kind_entries);
    copy_callback_value_to_destination(output_base, home_entry_list_mode_spawn_offsets);
    if (first_marked != 0) {
        output_base[8].bitmap_bit = 0x400;
        copy_callback_value_to_destination(&output_base[8], home_entry_one_marked_spawn_offsets);
    } else {
        output_base[9].bitmap_bit = 0x400;
        copy_callback_value_to_destination(&output_base[9], home_alternate_mode_spawn_offsets);
    }
    copy_callback_value_to_destination(&output_base[11], home_large_block_mode_spawn_offsets);
    copy_callback_value_to_destination(&output_base[10], home_shared_mode_spawn_offsets);
    return output_base;
}

/* Builds the entry list and flags entries according to the selected index. */
TownSpawnEntry *build_entry_list(s32 entry_index) {
    TownSpawnEntry *entries = town_selected_entry_output;

    if (entry_index != 0) {
        entries[entry_index].bitmap_bit = 0x400;
    }

    fill_records_from_selection_kinds(entries, home_entry_list_kind_entries);
    copy_callback_value_to_destination(entries, home_entry_list_mode_spawn_offsets);

    if (entry_index == 1) {
        entries[8].bitmap_bit = 0x400;
        copy_callback_value_to_destination(&entries[8], home_entry_one_marked_spawn_offsets);
    } else {
        entries[9].bitmap_bit = 0x400;
        copy_callback_value_to_destination(&entries[9], home_alternate_mode_spawn_offsets);
    }

    copy_callback_value_to_destination(&entries[11], home_large_block_mode_spawn_offsets);
    copy_callback_value_to_destination(&entries[10], home_shared_mode_spawn_offsets);
    return entries;
}

/* Initialize the shared buffer using the selected table entry and return it. */
TownSpawnEntry *build_selected_record_buffer(s32 entry_index) {
    TownSpawnEntry *buffer = home_selected_record_output;

    buffer->callback_id = town_selection_records[entry_index].value;
    fill_records_from_selection_kinds(buffer, home_selected_record_kind_entries);
    copy_callback_value_to_destination(&buffer[1], home_alternate_mode_spawn_offsets);
    copy_callback_value_to_destination(&buffer[2], home_shared_mode_spawn_offsets);
    return buffer;
}

/* Initializes four consecutive entries in home_four_record_output and returns their base address. */
TownSpawnEntry *build_four_record_value_block(void) {
    copy_callback_value_to_destination(home_four_record_output, home_large_block_mode_spawn_offsets);
    copy_callback_value_to_destination(&home_four_record_output[1], home_four_record_mode_spawn_offsets);
    copy_callback_value_to_destination(&home_four_record_output[2], home_alternate_mode_spawn_offsets);
    copy_callback_value_to_destination(&home_four_record_output[3], home_shared_mode_spawn_offsets);
    return home_four_record_output;
}

/* Process two locations in the data block and return its base address. */
TownSpawnEntry *build_two_record_value_block(void) {
    copy_callback_value_to_destination(town_callback_output, home_alternate_mode_spawn_offsets);
    copy_callback_value_to_destination(&town_callback_output[1], home_shared_mode_spawn_offsets);
    return town_callback_output;
}

/* Apply three value tables to consecutive global destinations and return their base. */
TownSpawnEntry *build_three_record_value_block(void) {
    copy_callback_value_to_destination(home_three_record_output, home_large_block_mode_spawn_offsets);
    copy_callback_value_to_destination(&home_three_record_output[1], home_alternate_mode_spawn_offsets);
    copy_callback_value_to_destination(&home_three_record_output[2], home_shared_mode_spawn_offsets);
    return home_three_record_output;
}
