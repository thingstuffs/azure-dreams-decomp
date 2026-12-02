#include "common.h"
#include "m2c_compat.h"
#include "town/scene.h"

typedef struct S_8065C17C_0 {
    u8 pad_00[0x20];
    s32 unk_20;
    s32 unk_24;
} S_8065C17C_0;   /* carpenter_current_row_pointer in cache_row_value_and_get_id */


#include "town/data.h"
extern S_8065C17C_0 *carpenter_current_row_pointer;

/* Cache the current record's unk_24 value and return its unk_20 value. */
s32 cache_row_value_and_get_id(void) {
    carpenter_cached_row_index = carpenter_current_row_pointer->unk_24;
    return carpenter_current_row_pointer->unk_20;
}
