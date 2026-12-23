#include "frontend/card/save_image.h"
#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"
#include "sdk/memory.h"



/* Copies 128 bytes from the source's offset 0x200 into a table entry and marks it active. */
void card_boot_cache_save_header(s32 entry_index, CardSaveImage *source) {
    const u8 *header = (const u8 *)source + 0x200;

    memcpy(&card_save_slot_metadata[entry_index], header, sizeof(*card_save_slot_metadata));
    card_save_slot_metadata[entry_index].marker = 1;
}
