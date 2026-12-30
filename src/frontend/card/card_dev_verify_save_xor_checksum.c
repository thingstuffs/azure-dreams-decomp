#include "frontend/card/save_image.h"
#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/checksum_trace_data.h"

/* Computes the game-save XOR checksum and compares it with the stored checksum. */
s32 card_dev_verify_save_xor_checksum(CardDevSaveWork *save) {
    u32 *word;
    u32 checksum;
    s32 count;

    checksum = 0;
    word = &save->dungeon_save_marker;
    if (save != NULL) {
        count = checksum;
    } else {
        count = checksum;
    }
    do {
        checksum ^= *word;
        word++;
        count++;
    } while (count < 0x1782);

    card_server_printf(checksum_trace_format, computed_checksum_label, checksum);
    card_server_printf(checksum_trace_format, saved_checksum_label,
                       save->checksum);
    return save->checksum == checksum;
}
