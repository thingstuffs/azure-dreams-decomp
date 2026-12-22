#include "common.h"
#include "engine/graphics.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "engine/resource.h"
#include "shared/item_menu.h"

/* Rebuilds the pointer buffer and links corresponding records from two sub-buffer banks. */
ItemMenuPart **rebuild_pointer_pool(u16 **buffer_slot, s32 entry_count, s32 clear_words)
{
    ItemMenuPart **entries;
    u16 **bank_slot;
    u16 *bank_bases[32];

    bzero(buffer_slot[0], clear_words * 4);
    entries = allocate_node_body(0x104);
    buffer_slot[0] = (u16 *) entries;
    buffer_slot += 1;
    if (entries != 0) {
        if (alloc_buffer_array(buffer_slot, (s32)((u32) entry_count >> 4) + 1) == 0) {
            entries = 0;
        } else {
            bank_slot = bank_bases;
            while (*buffer_slot != 0) {
                *bank_slot = *buffer_slot;
                buffer_slot++;
                bank_slot++;
            }
            if (alloc_buffer_array(buffer_slot, (s32)((u32) entry_count >> 4) + 1) == 0) {
                entries = 0;
            } else {
                bank_slot = bank_bases;
                while (*buffer_slot != 0) {
                    bank_slot[16] = *buffer_slot;
                    buffer_slot++;
                    bank_slot++;
                }
                if (entry_count > 0) {
                    s32 entry_index = 0;
                    u16 **banks = bank_bases;
                    ItemMenuPart **entry_slot = entries;
                    ItemMenuPart *record;
                    do {
                        s32 bank_index = (u32) entry_index >> 4;
                        s32 record_index = entry_index & 0xF;
                        entry_index++;
                        record = (ItemMenuPart *) banks[bank_index] + record_index;
                        *entry_slot = record;
                        record->position = (ItemMenuPartPosition *) banks[bank_index + 16] + record_index;
                        entry_slot++;
                    } while (entry_index < entry_count);
                }
                apply_display_block_defaults(entries, entry_count);
            }
        }
    }
    return entries;
}
