#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/service.h"
#include "main/data.h"

/* Notes whether the slot's save file is on the card and, if so, reads its header into the cache. Returns 0 only if
 * that read fails. */
s32 card_dev_load_slot_metadata(s32 slot_index) {
    char slot_path[32];
    s32 *directory_count;
    s32 lookup_result;
    s32 result;

    result = 1;
    card_dev_build_slot_path(slot_path, slot_index);
    if (card_selected_channel != DEV_CARD_PORT_ONE) {
        directory_count = dev_card_directory_counts + 1;
    } else {
        directory_count = dev_card_directory_counts;
    }
    lookup_result = card_devkit_has_directory_name_prefix(*directory_count, &slot_path[5]);
    card_slot_header_cache[slot_index].marker = lookup_result;
    if (lookup_result != 0) {
        result = card_dev_read_file_units_128(slot_path, &card_slot_header_cache[slot_index], 1, CARD_SLOT_HEADER_UNIT);
        card_slot_header_cache[slot_index].marker = 1;
    }
    return result;
}
