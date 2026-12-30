#include "common.h"
#include "engine/item.h"
#include "engine/util.h"
#include "engine/resource.h"

/* Fills the array with allocated buffers, flagging prior allocations and returning NULL on failure. */
void **alloc_buffer_array(void **buffers, s32 buffer_count) {
    s32 index;
    void *buffer;

    for (index = 0; index < buffer_count; index++) {
        buffer = alloc_node_body(0x82);
        buffers[index] = buffer;
        if (buffer == NULL) {
            release_null_terminated_entries(buffers);
            buffers = NULL;
            break;
        }
    }
    return buffers;
}
