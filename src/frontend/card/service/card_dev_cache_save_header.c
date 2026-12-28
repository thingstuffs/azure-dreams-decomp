#include "frontend/card/save_image.h"
#include "frontend/card/save_slot.h"
#include "sdk/libc.h"
#include "common.h"
#include "frontend/card/service.h"


/* Copy the save's header into the slot header cache and mark the slot occupied. */
void card_dev_cache_save_header(s32 entry_index, struct CardDevSaveWork *source) {
    const u8 *header = source->slot_header;

    memcpy(&card_slot_header_cache[entry_index], header, sizeof(*card_slot_header_cache));
    card_slot_header_cache[entry_index].marker = 1;
}
