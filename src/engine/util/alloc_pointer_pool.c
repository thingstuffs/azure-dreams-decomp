#include "common.h"
#include "engine/graphics.h"
#include "engine/util.h"
#include "engine/resource.h"
#include "shared/menu_display.h"

/* Allocates and initializes a fixed-size pool of pointers to paired 16-byte records. */
void *alloc_pointer_pool(void **pool_slot, s32 record_count)
{
    MenuDisplayNode **pool;
    MenuDisplayNode *nodes;
    MenuDisplayBlock *blocks;
    s32 i;

    pool = (*pool_slot = allocate_node_body(0x104));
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
