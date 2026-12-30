#include "common.h"
#include "frontend/card.h"
#include "frontend/card/service.h"
#include "frontend/card/server_imports.h"

/* Saves to a slot by way of the file of slot 5: an existing save is renamed to it, the new data is written there, and
 * it is renamed back. */
s32 card_dev_write_save_via_temporary_path(s32 entry_id, struct CardDevSaveWork *save) {
    u8 slot_path[32];
    u8 temporary_path[32];
    s32 result;

    card_dev_build_slot_path(slot_path, entry_id);
    card_dev_build_slot_path(temporary_path, CARD_TEMPORARY_SUFFIX);
    if (card_slot_header_cache[entry_id].marker != 0) {
        card_server_rename(slot_path, temporary_path);
    }
    card_dev_store_save_xor_checksum(save);
    result = card_dev_write_file_units_128(temporary_path, save, CARD_SAVE_FILE_UNITS, 0,
                                           card_slot_header_cache[entry_id].marker);
    if (result != 0) {
        card_dev_cache_save_header(entry_id, save);
    }
    card_server_rename(temporary_path, slot_path);
    return result;
}
