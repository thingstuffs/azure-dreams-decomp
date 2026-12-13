#include "frontend/card/save_image.h"
#include "modules/main_server_ship.h"
#include "common.h"
#include "main.h"
#include "sdk/memory.h"



/* Copies 128 bytes from the source's offset 0x200 into a table entry and marks it active. */
void card_boot_cache_save_header(s32 entry_index, CardSaveImage *source) {
    const u8 *header = (const u8 *)source + 0x200;
    CardSaveSlot *base;
    CardSaveSlot *entry;
    CardSaveSlot *final_base;
    s32 final_offset;
    CardSaveSlot *final_entry;

    base = card_save_slot_metadata;
    entry = &base[entry_index];
    memcpy(entry, header, 0x80);
    final_offset = entry_index * sizeof(*base);
    final_base = card_save_slot_metadata;
    final_entry = (CardSaveSlot *)((u8 *)final_base + final_offset);
    final_entry->fields.marker = 1;
}
