#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"



/* Returns the first value in the indexed 32-word entry. */
s32 card_boot_get_slot_marker(s32 entry_index) {
    return card_save_slot_metadata[entry_index].marker;
}
