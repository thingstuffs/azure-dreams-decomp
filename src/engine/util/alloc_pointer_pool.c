#include "common.h"
#include "engine/graphics.h"
#include "engine/util.h"
#include "engine/resource.h"
#include "shared/menu_display.h"

/* Fixed 0x104-byte allocator (matched at gcc 2.8.1, defined in src/code7.c);
   only the size arg is set explicitly by callers of this shape. */

/* Allocates and initializes a fixed-size pool of pointers to paired 16-byte records. */
void *alloc_pointer_pool(void **storage, s32 record_count)
{
    MenuDisplayNode **pool;
    u8 *cursor;
    s32 record_index;

    pool = (*storage = allocate_node_body(0x104));
    if (pool != 0) {
        cursor = (u8 *)&pool[record_count];
        for (record_index = 0; record_index < record_count; record_index++) {
            pool[record_index] = (MenuDisplayNode *)cursor;
            cursor += sizeof(MenuDisplayNode);
        }
        for (record_index = 0; record_index < record_count; record_index++) {
            pool[record_index]->block = (MenuDisplayBlock *)cursor;
            cursor += sizeof(MenuDisplayBlock);
        }
        apply_display_block_defaults(pool, record_count);
    }
    return pool;
}
