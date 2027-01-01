#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"

/* Notes whether the slot's save file is on the card and, if so, reads its header. Returns 0 only if that read fails. */
s32 card_boot_load_slot_metadata(s32 slot) {
    char slot_path[32];
    s32 *directory_count;
    CardSaveSlot *slot_table;
    CardSaveSlot *slot_state;
    s32 lookup_result;
    s32 result;

    result = 1;
    card_boot_build_slot_path(slot_path, slot);
    directory_count = &card_directory_counts[0];
    if (card_selected_channel_alias[0] != BOOT_CARD_PORT_ONE) {
        directory_count = &card_directory_counts[1];
    }
    lookup_result = card_boot_has_directory_name_prefix(*directory_count, slot_path + 5);
    slot_table = card_save_slot_metadata;
    slot_state = &slot_table[slot];
    slot_state->marker = lookup_result;
    if (lookup_result != 0) {
        result = card_boot_read_file_units_128(slot_path, slot_state, 1, CARD_SLOT_HEADER_UNIT);
        slot_state->marker = 1;
    }
    return result;
}
