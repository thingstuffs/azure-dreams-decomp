#ifndef SHARED_MENU_DISPLAY_H
#define SHARED_MENU_DISPLAY_H

#include "common.h"
#include "shared/gpu_packets.h"

/* Display nodes and blocks shared by engine selection menus and card panels.
 * Keep the existing tags for consumers that forward-declare them. The block
 * is sixteen bytes and the node links it alongside its position-vector data. */
typedef union CardDisplayBlock {
    s32 words[4];
    struct {
        s32 unk_00;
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
    s32 draw_commands; /* command list; the drawer skips a node whose word is zero; card code also keeps integer handles here */
    MenuDisplayBlock *block;
    DisplayPositionWords *vector;
    s32 next; /* next node of the chain, or zero; card code stores linker results declared s32 here */
} MenuDisplayNode;

#endif
