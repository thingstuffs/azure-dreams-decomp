#include "common.h"
#include "engine/sprite.h"
#include "engine/util.h"
#include "slus.h"
#include "shared/item_menu.h"

/* Skip live entries and allocate size / 21 + 1 slots, returning their pointer or NULL on failure. */
StorageVector **allocate_entry_slots(u16 **entries, u32 size, s32 skip_limit)
{
    s32 skip_count;
    u16 **slots;

    skip_count = count_nonzero_word_prefix(entries, skip_limit);
    slots = entries + skip_count;
    if (!alloc_buffer_array(slots, size / 21 + 1)) {
        slots = 0;
    }
    return (StorageVector **) slots;
}
