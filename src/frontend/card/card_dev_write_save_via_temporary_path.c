#include "common.h"
#include "frontend/card.h"
#include "frontend/card/service.h"
#include "frontend/card/server_imports.h"

/* Saves to a slot by way of the file of slot 5: an existing save is renamed to it, the new data is written there, and
 * it is renamed back. */
s32 card_dev_write_save_via_temporary_path(s32 entry_id, struct CardDevSaveWork *request_id) {
    u8 entry_buffer[32];
    u8 work_buffer[32];
    s32 result;

    card_dev_build_slot_path(entry_buffer, entry_id);
    card_dev_build_slot_path(work_buffer, 5);
    if (card_slot_header_cache[entry_id].marker != 0) {
        rename_8007CAD8(entry_buffer, work_buffer);
    }
    card_dev_store_save_xor_checksum(request_id);
    result = card_dev_write_file_units_128(work_buffer, request_id, 0xC0, 0, card_slot_header_cache[entry_id].marker);
    if (result != 0) {
        card_dev_cache_save_header(entry_id, request_id);
    }
    rename_8007CAD8(work_buffer, entry_buffer);
    return result;
}
