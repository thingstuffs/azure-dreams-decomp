#include "common.h"
#include "engine/sprite.h"
#include "slus.h"
#include "engine/resource.h"

/* Count consecutive non-null pointers up to the limit. */
s32 count_nonzero_word_prefix(void **entries, s32 limit)
{
    s32 count = 0;

    if (limit > 0) {
        do {
            if (*entries == 0) {
                break;
            }
            count++;
            entries++;
        } while (count < limit);
    }
    return count;
}

/* Allocates a 0x104-byte block, stores its address at the looked-up array index, and returns it. */
void *append_allocated_node_body(void **buffers, s32 scan_limit)
{
    s32 index = count_nonzero_word_prefix(buffers, scan_limit);
    void *node_body = allocate_node_body(0x104);
    buffers[index] = node_body;
    return node_body;
}
