#include "common.h"

#include "engine/object.h"
#include "slus/data.h"

#define PVAL(p)     ((u32)(p))

/*
 * Returns the first unused slot in the twenty-entry pool, or NULL if full.
 */
WindowModel *find_free_pool_record(void) {
    WindowModel *slot = runtime_object_pool;
    s32 slot_index;

    for (slot_index = 0; slot_index < 20; slot_index++, slot++) {
        if ((slot->in_use & 0xFF) == 0)
            return slot;
    }
    return NULL;
}
