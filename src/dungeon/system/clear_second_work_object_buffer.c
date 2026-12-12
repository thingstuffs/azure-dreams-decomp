#include "common.h"
#include "dungeon/menu.h"
#include "dungeon/menu/selection.h"

typedef struct S_800255D0_0 {
    u8 pad_00[0x14];
    ObjectNodeHeader *parent;
} S_800255D0_0;   /* arg0 in clear_second_work_object_buffer */

/* Clears the object buffer of the record's work (the work's second value, +0x48) and returns success. */
s32 clear_second_work_object_buffer(S_800255D0_0 *record) {
    clear_object_buffer_and_state(get_second_work_value(record->parent));
    return 1;
}
