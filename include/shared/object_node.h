#ifndef SHARED_OBJECT_NODE_H
#define SHARED_OBJECT_NODE_H

/* ObjectNodeHeader: the 0x20-byte object-list node header that precedes an object's record. allocate_list_node(flags,
 * head) takes a free node, clears it (0x49 words), links it at *head (node->next = *head; *head = node; node->pprev =
 * head; next->pprev = &node->next), sets +0x1E = flags | 0x4000 and, for the flags that ask for a sprite or a position,
 * points +0x0C or +0x08 into the node's payload. scene_object_list_anchor is a statically allocated node (dungeon,
 * town), mostly passed as `head` (a node's `next` slot is the head of the list linked behind it). Town code reaches the
 * record behind it as town_player_record. */
/* Object-list header preceding a callback-specific body.
 * reset_node_pool seeds free nodes; allocate_list_node clears and links each allocated node. */
#include "shared/object_node_flags.h"

struct ObjectPosition;

struct SpriteFrameState;

typedef struct ObjectNodeHeader {
    /* 0x00 */ struct ObjectNodeHeader *next; /* next object in this list, or null at the end */
    /* 0x04 */ struct ObjectNodeHeader **pprev; /* address of the list slot that points to this node; supports constant-time unlinking */
    /* 0x08 */ struct ObjectPosition *position; /* optional 0x18-byte motion record; null unless a bit of NODE_POSITION_MASK was asked for; lives as long as the node */
    /* 0x0C */ struct SpriteFrameState *sprite; /* optional sprite/render part; NODE_ANIMATION, NODE_SPRITE or NODE_PLAIN_SPRITE select its length; lifetime follows the node.
                * The registered draw routine decides the record: draw_linked_lit_meshes reads a LitMeshSprite here, whose
                * word +0x08 is a mesh number (not the part list) and whose halfword +0x20 is the Z scale (not a width). */
    /* 0x10 */ void (*update_callback)(); /* run_active_node_callbacks calls it with (body, position, sprite): the node's own record, ObjectPosition * and SpriteFrameState *.
                * No parameter list is written because the first argument is a different record for each kind of node. */
    /* 0x14 */ void *draw_prev; /* what points to this node in the chain of its draw callback: the previous node, or for the first
                * node the address of its slot in registered_draw_objects. unlink_node tells the two apart by the address;
                * null while the node is not registered. */
    /* 0x18 */ struct ObjectNodeHeader *chain_next; /* next object registered for the same draw callback, or null */
    /* 0x1C */ unsigned short draw_slot; /* registered_draw_objects slot index stored by register_node */
    /* 0x1E */ unsigned short flags; /* allocation/control bits: 0x400 skips update, 0x4000 marks active, 0x8000 requests unlink/removal */
} ObjectNodeHeader;

#define NODE_BODY(node) ((void *)((ObjectNodeHeader *)(node) + 1))
#define NODE_HEADER(body) ((ObjectNodeHeader *)(body) - 1)

extern ObjectNodeHeader scene_object_list_anchor;
/* The first node in use and the first free node of the pool. */
extern ObjectNodeHeader *active_node_list_head;
extern ObjectNodeHeader *free_node_list_head;

/* Draw-callback registry (SLUS .bss, 32 slots): register_node files a node under its draw callback's slot and
 * registered_draw_objects[slot] heads that callback's chain (draw_prev / chain_next / draw_slot above);
 * dispatch_registered_draw_callbacks calls each callback with the chain's body, position and sprite. Every draw
 * routine declares these three, named or not: a C caller that passes a fixed set of typed values to every routine of
 * a family (this dispatcher, a callback table) gives the family its signature; a script or the deferred list, which
 * hands the same raw words to everybody, does not. The array is written without a parameter list, because the body is
 * a different record for each kind of node. */
#define DRAW_CALLBACK_COUNT 32
extern int (*registered_draw_callbacks[DRAW_CALLBACK_COUNT])();
extern ObjectNodeHeader *registered_draw_objects[DRAW_CALLBACK_COUNT];
/* What a node carries beside its body, asked for with the flags given to the allocators (engine/node/allocate_list_node.c).
 * The sprite record comes in three lengths, and the longest one asked for counts; every request but none at all and
 * NODE_EVICTABLE alone brings a position record too. */
#define NODE_PLAIN_SPRITE 0x1 /* sprite record up to angle_x: frame, colour, palette and flags */
#define NODE_SPRITE 0x2 /* sprite record up to offset_y: with rotation and scale as well */
#define NODE_SPRITE_4 0x4 /* the same request as NODE_SPRITE */
#define NODE_POSITION 0x10
#define NODE_ANIMATION 0x100 /* whole sprite record: with tile, room and animation as well */
#define NODE_WITH_PLAIN_SPRITE (NODE_POSITION | NODE_PLAIN_SPRITE)
#define NODE_WITH_SPRITE (NODE_POSITION | NODE_SPRITE)
#define NODE_WITH_ANIMATION (NODE_POSITION | NODE_SPRITE | NODE_ANIMATION)
#define NODE_TOWN_OBJECT 0x24 /* objects of the town have these two bits as well: NODE_SPRITE_4, and 0x20, which nothing tests */
/* The tests of the allocators. 0x40 asks for the short sprite record like NODE_PLAIN_SPRITE; no caller gives it. */
#define NODE_PLAIN_SPRITE_MASK (NODE_PLAIN_SPRITE | 0x40)
#define NODE_SPRITE_MASK (NODE_SPRITE | NODE_SPRITE_4)
#define NODE_POSITION_MASK (NODE_POSITION | NODE_PLAIN_SPRITE_MASK | NODE_SPRITE_MASK | NODE_ANIMATION)

/* Returns pool storage containing this header and a flag-selected body. */
ObjectNodeHeader *allocate_flagged_object_node(int flags);

/* Byte distance between ObjectNodeHeader and the body used by its callbacks. */
enum NodeLayout {
    NODE_HEADER_BYTES = 0x20, /* Step past the header to reach the body or back from the body to its header */
};

/* The node allocation flags determine how many bytes of SpriteFrameState to reserve. */
enum NodeSpriteSize {
    NODE_PLAIN_SPRITE_BYTES = 0x18, /* A sprite record without its last rotation angles */
    NODE_SPRITE_BYTES = 0x24, /* Reserve the sprite fields including rotation and scale */
    NODE_ANIMATION_BYTES = 0x30, /* Reserve the entire animated sprite record */
};

/* The optional ObjectPosition occupies this many bytes ahead of the sprite tail. */
enum NodePositionSize {
    NODE_POSITION_BYTES = 0x18, /* Reserve the position record ahead of any sprite data */
};

#endif
