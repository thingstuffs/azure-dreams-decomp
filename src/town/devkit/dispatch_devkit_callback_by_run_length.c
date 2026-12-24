#include "common.h"
#include "town/devkit.h"
#include "town/data.h"

typedef s32 (*TownCallback)(s32);
typedef struct {
    TownCallback callback[3];
} TownCallbackTable;

extern const TownCallbackTable devkit_run_length_callbacks;

/* Call the callback for the number of set flags at the head of the list and return its result. */
s32 dispatch_devkit_callback_by_run_length(void) {
    TownCallbackTable callbacks;
    s16 *flag_ids;
    s16 *flag_cursor;
    s32 *flag_words;
    s32 matched_count;
    s32 id;
    s32 bits;
    s32 one;

    callbacks = devkit_run_length_callbacks;
    flag_ids = &devkit_flag_ids[4];
    matched_count = 0;
    if (*flag_ids != 0) {
        flag_words = devkit_flag_state->words;
        one = 1;
        flag_cursor = flag_ids;
        do {
            id = *flag_cursor;
            bits = flag_words[id / 32] & (one << (id % 32));
            if (bits == 0) {
                break;
            }
            matched_count++;
            flag_cursor++;
        } while (*flag_cursor != 0);
    }
    return callbacks.callback[matched_count](matched_count);
}
