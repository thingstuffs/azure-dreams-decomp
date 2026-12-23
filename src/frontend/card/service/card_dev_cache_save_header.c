#include "frontend/card/save_image.h"
#include "frontend/card/save_slot.h"
#include "sdk/libc.h"
#include "common.h"
#include "frontend/card/service.h"


/* Copy 128 bytes from the source's offset 0x200 into an entry and mark it active. */
void card_dev_cache_save_header(s32 entry_index, struct CardDevSaveWork *source) {
    const u8 *header = (const u8 *)source + 0x200;

    memcpy(&card_slot_header_cache[entry_index], header, sizeof(*card_slot_header_cache));
    card_slot_header_cache[entry_index].marker = 1;
}
