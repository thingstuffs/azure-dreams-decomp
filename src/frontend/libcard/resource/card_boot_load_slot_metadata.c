#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"





/* Notes whether the slot's save file is on the card and, if so, reads its header. Returns 0 only if that read fails. */
s32 card_boot_load_slot_metadata(s32 slot) {
    char record_data[32];
    s32 *source_id;
    CardSaveSlot *state_base;
    CardSaveSlot *slot_state;
    s32 lookup_result;
    s32 result;

    result = 1;
    card_boot_build_slot_path(record_data, slot);
    source_id = &card_directory_counts[0];
    if (card_selected_channel_alias[0] != 0) {
        source_id = &card_directory_counts[1];
    }
    lookup_result = card_boot_has_directory_name_prefix(*source_id, record_data + 5);
    state_base = card_save_slot_metadata;
    slot_state = &state_base[slot];
    slot_state->marker = lookup_result;
    if (lookup_result != 0) {
        result = card_boot_read_file_units_128(record_data, slot_state, 1, 4);
        slot_state->marker = 1;
    }
    return result;
}
