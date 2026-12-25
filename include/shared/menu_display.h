#ifndef SHARED_MENU_DISPLAY_H
#define SHARED_MENU_DISPLAY_H

#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/item_menu.h"

/* Display nodes and blocks shared by engine selection menus and card panels.
 * Keep the existing tags for consumers that forward-declare them. The block
 * is sixteen bytes and the node links it alongside its position-vector data. */
/* UNION: draw_tinted_node_sprites reads one node block through fields (x, y, depth, scales, mode) and its
 * colour through words[0], and copies the child block into its work area as four words before reading fields
 * of that copy; fade_effect_parts steps fields.depth and fields.x of one block and then rewrites its colour
 * bytes through color; animate_six_entry_selection_cursor stores fields.y of the cursor block and reads the
 * same halfword back through unsigned_position. */
typedef union CardDisplayBlock {
    s32 words[4];
    struct {
        s32 tint; /* the colour word: the same bytes as words[0] and color */
        s16 scale_x; /* draw_tinted_node_sprites scales the head node's children by these (ScaleMatrix) */
        s16 scale_y;
        s16 x;
        s16 y;
        s16 depth;
        u8 unk_0E;
        u8 mode;
    } fields;
    struct { u8 r, g, b, pad_03; } color;
    struct { u8 pad_00[0xA]; u16 y; } unsigned_position;
} MenuDisplayBlock;

/* Resident initial values copied into the block and vector linked by each menu display node. */
extern MenuDisplayBlock display_block_defaults;
extern DisplayPositionWords display_vector_defaults;

/* Sixteen-byte display node walked by draw_tinted_node_sprites: a node body's header sprite slot holds the
 * head node, whose block and vector place the whole chain; each following node draws its command list with
 * its own block (tint, scale, position, ordering depth) and vector (rotation and offset). */
typedef struct CardDisplayNode {
    void *draw_commands; /* template or generated command list; null hides the node */
    MenuDisplayBlock *block;
    StorageVector *vector;
    struct CardDisplayNode *next; /* next node of the chain, or zero (link_indexed_entry_chain, the card linkers) */
} MenuDisplayNode;

/* Display head of a body whose chain links item-menu parts. The head places the whole chain.
 * The linked parts each supply their own position. */
typedef struct MenuPartsDrawRoot {
    void *draw_commands;
    MenuDisplayBlock *block;
    StorageVector *vector;
    ItemMenuPart *next;
} MenuPartsDrawRoot;

#endif
