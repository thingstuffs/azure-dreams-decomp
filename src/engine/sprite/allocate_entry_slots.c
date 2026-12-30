#include "common.h"
#include "engine/sprite.h"
#include "engine/util.h"
#include "slus.h"
#include "shared/item_menu.h"

/* Skip live entries and allocate size / 21 + 1 slots, returning their pointer or NULL on failure. */
StorageVector **alloc_entry_slots(void **entries, u32 size, s32 skip_limit) {
    void **slots;

    slots = entries + count_nonzero_word_prefix(entries, skip_limit);
    if (!alloc_buffer_array(slots, size / MENU_VECTORS_PER_BANK + 1)) {
        slots = NULL;
    }
    return (StorageVector **) slots;
}
