#include "common.h"
#include "engine/item.h"
#include "engine/util.h"
#include "engine/resource.h"

/* Fills the array with allocated buffers, flagging prior allocations and returning NULL on failure. */
void **alloc_buffer_array(void **buffers, s32 buffer_count)
{
    s32 index;
    void *buffer;

    for (index = 0; index < buffer_count; index++) {
        buffer = allocate_node_body(0x82);
        buffers[index] = buffer;
        if (buffer == 0) {
            release_null_terminated_entries(buffers);
            buffers = 0;
            break;
        }
    }
    return buffers;
}
