#include "common.h"
#include "engine/sprite.h"
#include "slus.h"
#include "engine/resource.h"

/* Count nonzero entries up to the supplied limit. */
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
void *append_allocated_node_body(void **buffers, s32 lookup_key)
{
    s32 index = count_nonzero_word_prefix(buffers, lookup_key);
    void *value = allocate_node_body(0x104);
    buffers[index] = value;
    return value;
}
