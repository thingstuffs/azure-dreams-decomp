#include "common.h"
#include "engine/graphics.h"
#include "engine/util.h"
#include "engine/resource.h"
#include "shared/menu_display.h"

/* Only the size argument of allocate_node_body is set by this caller. */

/* Allocates and initializes a fixed-size pool of pointers to paired 16-byte records. */
void *alloc_pointer_pool(void **storage, s32 record_count)
{
    MenuDisplayNode **pool;
    MenuDisplayNode *nodes;
    MenuDisplayBlock *blocks;
    s32 i;

    pool = (*storage = allocate_node_body(0x104));
    if (pool != 0) {
        nodes = (MenuDisplayNode *)(pool + record_count);
        for (i = 0; i < record_count; i++) {
            pool[i] = nodes++;
        }
        blocks = (MenuDisplayBlock *)nodes;
        for (i = 0; i < record_count; i++) {
            pool[i]->block = &blocks[i];
        }
        apply_display_block_defaults(pool, record_count);
    }
    return pool;
}
