#include "frontend/card/save_image.h"
#include "frontend/libcard/boot_card_server_state.h"
#include "common.h"
#include "main.h"
#include "sdk/memory.h"



/* Copies the save image's slot header into the slot's metadata and marks the slot occupied. */
void card_boot_cache_save_header(s32 entry_index, CardSaveImage *source) {
    const u8 *header = source->slot_header;

    memcpy(&card_save_slot_metadata[entry_index], header, sizeof(*card_save_slot_metadata));
    card_save_slot_metadata[entry_index].marker = 1;
}
