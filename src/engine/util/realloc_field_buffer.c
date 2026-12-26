#include "common.h"
#include "engine/graphics.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "engine/resource.h"
#include "shared/item_menu.h"

/* Rebuilds the pointer buffer and links corresponding records from two sub-buffer banks. */
ItemMenuPart **rebuild_pointer_pool(void **buffer_slot, s32 entry_count, s32 clear_words)
{
    ItemMenuPart **entries;
    s32 bank;
    struct {
        ItemMenuPart *parts[16];
        ItemMenuPartPosition *positions[16];
    } banks;

    bzero(buffer_slot[0], clear_words * 4);
    entries = allocate_node_body(0x104);
    buffer_slot[0] = entries;
    buffer_slot += 1;
    if (entries != 0) {
        if (alloc_buffer_array(buffer_slot, ((u32) entry_count >> 4) + 1) == 0) {
            entries = 0;
        } else {
            for (bank = 0; *buffer_slot != 0; bank++) {
                banks.parts[bank] = (ItemMenuPart *)*buffer_slot;
                buffer_slot++;
            }
            if (alloc_buffer_array(buffer_slot, ((u32) entry_count >> 4) + 1) == 0) {
                entries = 0;
            } else {
                for (bank = 0; *buffer_slot != 0; bank++) {
                    banks.positions[bank] = (ItemMenuPartPosition *)*buffer_slot;
                    buffer_slot++;
                }
                if (entry_count > 0) {
                    s32 entry_index = 0;
                    ItemMenuPart *record;
                    do {
                        s32 bank_index = (u32) entry_index >> 4;
                        s32 record_index = entry_index & 0xF;
                        record = &banks.parts[bank_index][record_index];
                        entries[entry_index] = record;
                        record->position = &banks.positions[bank_index][record_index];
                        entry_index++;
                    } while (entry_index < entry_count);
                }
                apply_display_block_defaults(entries, entry_count);
            }
        }
    }
    return entries;
}
