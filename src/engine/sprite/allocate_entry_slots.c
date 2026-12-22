#include "common.h"
#include "engine/sprite.h"
#include "engine/util.h"
#include "slus.h"
#include "shared/item_menu.h"

/* Skip live entries and allocate size / 21 + 1 slots, returning their pointer or NULL on failure. */
StorageVector **allocate_entry_slots(u16 **entries, u32 size, s32 skip_limit)
{
    u16 **slots;

    slots = entries + count_nonzero_word_prefix(entries, skip_limit);
    if (!alloc_buffer_array(slots, size / 21 + 1)) {
        slots = 0;
    }
    return (StorageVector **) slots;
}
