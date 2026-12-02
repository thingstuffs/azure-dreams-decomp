#include "common.h"
#include "town/devkit.h"

typedef s32 (*Callback)(s32);

typedef struct CallbackTable { Callback entry[3]; } CallbackTable;
extern CallbackTable devkit_leading_flag_callbacks;

/* Dispatch a callback based on the number of leading set flags in the ID list. */
s32 dispatch_by_leading_id_flags(void) {
    CallbackTable callbacks;
    s16 *flag_cursor;
    s32 set_count;
    u8 *flag_bits;
    s32 flag_id;
    s16 *flag_ids;

    callbacks = devkit_leading_flag_callbacks;
    flag_ids = devkit_leading_flag_ids;
    set_count = 0;
    if (*flag_ids != 0) {
        s32 flag_group;
        flag_bits = devkit_state_block_pointer;
        flag_cursor = flag_ids;
        do {
        flag_id = (s32)*flag_cursor;
        flag_group = flag_id / 32;
        flag_cursor++;
        if (((s32)flag_bits[flag_group] >> (flag_id % 32)) & 1) {
            set_count++;
        } else {
            break;
        }
        } while (*flag_cursor != 0);
    }
    return callbacks.entry[set_count](set_count);
}
