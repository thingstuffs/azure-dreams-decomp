#include "common.h"
#include "dungeon/system.h"

typedef void (*Func)(u32);

extern Func indexed_record_clear_callbacks[];

/* Calls the indexed handler with its record argument and clears the record state. */
void call_indexed_handler_and_clear(s32 *record) {
    s32 handler_index = record[3];

    indexed_record_clear_callbacks[handler_index](record[handler_index + 8]);
    record[-4] = 0;
}
