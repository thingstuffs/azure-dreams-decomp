#ifndef SHARED_MENU_DISPLAY_H
#define SHARED_MENU_DISPLAY_H

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/item_menu.h"

/* Display nodes and blocks shared by engine selection menus and card panels.
 * The block is sixteen bytes and the node links it alongside its position-vector data. */
/* Resident initial values copied into the block and vector linked by each menu display node. */
extern MenuDisplayBlock display_block_defaults;
extern DisplayPositionWords display_vector_defaults;

/* Sixteen-byte display node walked by draw_tinted_node_sprites: a node body's header sprite slot holds the
 * head node, whose block and vector place the whole chain; each following node draws its command list with
 * its own block (tint, scale, position, ordering depth) and vector (rotation and offset). */
typedef struct MenuDisplayNode {
    void *draw_commands; /* template or generated command list; null hides the node */
    MenuDisplayBlock *block;
    StorageVector *vector;
    struct MenuDisplayNode *next; /* next node of the chain, or zero (link_indexed_entry_chain, the card linkers) */
} MenuDisplayNode;

/* One coordinate of a menu part, passed as a record to the two routines that set a part up at a place
 * (initialize_positioned_display_templates, init_display_blocks_at_position). Both load it from the stack before
 * they copy the default block, as a record argument is; a plain s32 is loaded only where it is stored. */
typedef struct MenuPartCoordinate {
    s32 value;
} MenuPartCoordinate;

#endif
