#include "frontend/card/save_image.h"
#include "frontend/card/save_slot.h"
#include "common.h"
#include "frontend/card/service.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"

/* Reads a selected card file and, after a successful data check, writes its cached slot header. */
s32 card_dev_read_save_and_rewrite_header(s32 index, CardDevSaveWork *save) {
    u8 slot_path[32];
    s32 result;

    card_dev_build_slot_path(slot_path, index);
    result = card_dev_read_file_units_128(slot_path, save, CARD_SAVE_FILE_UNITS, 0);
    if (result != 0) {
        result = card_dev_verify_save_xor_checksum(save);
        if (result != 0) {
            result = card_dev_write_file_units_128(slot_path, &card_slot_header_cache[index], 1, CARD_SLOT_HEADER_UNIT,
                                                   card_slot_header_cache[index].marker);
        } else {
            card_server_puts(dev_card_invalid_data_message);
        }
    }
    return result;
}
