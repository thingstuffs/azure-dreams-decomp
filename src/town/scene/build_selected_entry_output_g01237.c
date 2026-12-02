/* Build selected entry output.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - PR:town/ll34_3e5000_80016000:80017ADC, PR:town/ll34_3e5000_80016000:80017AE8, PR:town/ll34_3e5000_80016000:80017AF4, PR:town/ll34_3e5000_80016000:80017B00, PR:town/ll34_3e5000_80016000:80017B0C, PR:town/ll34_3e5000_80016000:80017B18.
 */
#include "town/scene/build_selected_entry_output_g01237.h"
#include "town/scene.h"
#include "town/player/state.h"

/* Sets entry flags from record state and selection, then prepares the output buffer. */
u8 *build_selected_entry_output(s32 selected_index) {
    s32 entry_index;
    s32 first_marked;
    u8 *output_base;
    TownIndexedValueRecord *record;
    S_8001A86C_0 *entry;

    first_marked = 0;
    output_base = &town_selected_entry_output;
    if (selected_index != 0) {
        for (entry_index = 1; entry_index < 8; entry_index++) {
            record = &town_selection_records[entry_index];
            entry = (S_8001A86C_0 *)(output_base + entry_index * 0x14);
            if (get_script_flag_mask(record->flag) != 0) {
                if (record->condition != 0) {
                    entry->unk_02 = 0x400;
                    if (entry_index == 1) {
                        first_marked = 1;
                    }
                } else if (selected_index == entry_index) {
                    entry->unk_02 = 0x400;
                }
            }
        }

    }

    fill_records_from_selection_kinds(output_base, &home_entry_list_kind_entries);
    copy_callback_value_to_destination(output_base, &D_80017AE8);
    if (first_marked != 0) {
        *(s16 *)(output_base + 0xA2) = 0x400;
        copy_callback_value_to_destination(output_base + 0xA0, &D_80017B00);
    } else {
        *(s16 *)(output_base + 0xB6) = 0x400;
        copy_callback_value_to_destination(output_base + 0xB4, &D_80017B0C);
    }
    copy_callback_value_to_destination(output_base + 0xDC, &D_80017AF4);
    copy_callback_value_to_destination(output_base + 0xC8, &D_80017B18);
    return output_base;
}

/* Builds the entry list and flags entries according to the selected index. */
void *build_entry_list(s32 entry_index) {
    u8 *entries = &town_selected_entry_output;

    if (entry_index != 0) {
        *(s16 *)(entries + (entry_index * 0x14) + 2) = 0x400;
    }

    fill_records_from_selection_kinds(entries, &home_entry_list_kind_entries);
    copy_callback_value_to_destination(entries, &D_80017AE8);

    if (entry_index == 1) {
        *(s16 *)(entries + 0xA2) = 0x400;
        copy_callback_value_to_destination(entries + 0xA0, &D_80017B00);
    } else {
        *(s16 *)(entries + 0xB6) = 0x400;
        copy_callback_value_to_destination(entries + 0xB4, &D_80017B0C);
    }

    copy_callback_value_to_destination(entries + 0xDC, &D_80017AF4);
    copy_callback_value_to_destination(entries + 0xC8, &D_80017B18);
    return entries;
}

/* Initialize the shared buffer using the selected table entry and return it. */
void *build_selected_record_buffer(s32 entry_index) {
    u8 *buffer = home_selected_record_output;

    *(s32 *)(buffer + 0xC) = town_selection_records[entry_index].value;
    fill_records_from_selection_kinds(buffer, &home_selected_record_kind_entries);
    copy_callback_value_to_destination(buffer + 0x14, &D_80017B0C);
    copy_callback_value_to_destination(buffer + 0x28, &D_80017B18);
    return buffer;
}

/* Initializes four consecutive entries in home_four_record_output and returns their base address. */
s32 *build_four_record_value_block(void) {
    copy_callback_value_to_destination(&home_four_record_output, &D_80017AF4);
    copy_callback_value_to_destination(&home_four_record_output + 0x14, &D_80017B24);
    copy_callback_value_to_destination(&home_four_record_output + 0x28, &D_80017B0C);
    copy_callback_value_to_destination(&home_four_record_output + 0x3C, &D_80017B18);
    return &home_four_record_output;
}

/* Process two locations in the data block and return its base address. */
s32 *build_two_record_value_block(void) {
    copy_callback_value_to_destination(&town_callback_output, &D_80017B0C);
    copy_callback_value_to_destination(&town_callback_output + 0x14, &D_80017B18);
    return &town_callback_output;
}

/* Apply three value tables to consecutive global destinations and return their base. */
s32 *build_three_record_value_block(void) {
    copy_callback_value_to_destination(&home_three_record_output, &D_80017AF4);
    copy_callback_value_to_destination(&home_three_record_output + 0x14, &D_80017B0C);
    copy_callback_value_to_destination(&home_three_record_output + 0x28, &D_80017B18);
    return &home_three_record_output;
}
