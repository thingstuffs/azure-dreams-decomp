#ifndef SHARED_OBJECT_NODE_H
#define SHARED_OBJECT_NODE_H

/* ObjectNodeHeader: the 0x20-byte object-list node header that precedes an object's record.
 * allocate_list_node(flags, head) takes a free node, clears it (0x49 words), links it at *head (node->next =
 * *head; *head = node; node->pprev = head; next->pprev = node), sets +0x1E = flags | 0x4000 and points +0x0C
 * and +0x08 into the node's payload.
 * D_80083498 (scene_object_list_anchor) is a statically allocated node (dungeon, town), mostly passed as
 * `head` (a node's `next` slot is the head of the list linked behind it).
 * reset_object_entries_from_descriptor clears flag 0x2000 at +0x1E before handing it to
 * create_resource_transition_card (object task). Its record half, D_800834B8 (= +0x20), keeps its own
 * declaration: town code forms its base at that address and reaches this header at -0x18, -0x14 and -0x10.
 * Script variable slot 26 is V_pobj and points at 0x80083498, which fits an object-list head. Other fields
 * stay unk_. */
/* Object-list header preceding a callback-specific body.
 * reset_node_pool seeds free nodes; allocate_list_node clears and links each allocated node. */
struct ObjectPosition;

struct SpriteFrameState;

typedef struct ObjectNodeHeader {
    /* 0x00 */ struct ObjectNodeHeader *next; /* next object in this list, or null at the end */
    /* 0x04 */ struct ObjectNodeHeader **pprev; /* address of the list slot that points to this node; supports constant-time unlinking */
    /* 0x08 */ struct ObjectPosition *position; /* optional 0x18-byte motion record; null unless flags include 0x157; lives as long as the node */
    /* 0x0C */ struct SpriteFrameState *sprite; /* optional sprite/render part; flags 0x100, 0x6 or 0x41 select its payload offset; lifetime follows the node.
                * The registered draw routine decides the record: draw_linked_lit_meshes reads a LitMeshSprite here, whose
                * word +0x08 is a mesh number (not the part list) and whose halfword +0x20 is the Z scale (not a width). */
    /* 0x10 */ void (*update_callback)(); /* run_active_node_callbacks calls it with (body, position, sprite): the node's own record, ObjectPosition * and SpriteFrameState *.
                * No parameter list is written because the first argument is a different record for each kind of node. */
    /* 0x14 */ struct ObjectNodeHeader *draw_prev; /* draw-registration backlink: the previous node registered for the same draw callback, or the registered_draw_objects slot that heads the chain (register_node/unlink_node) */
    /* 0x18 */ struct ObjectNodeHeader *chain_next; /* next object registered for the same draw callback, or null */
    /* 0x1C */ unsigned short draw_slot; /* registered_draw_objects slot index stored by register_node */
    /* 0x1E */ unsigned short flags; /* allocation/control bits: 0x400 skips update, 0x4000 marks active, 0x8000 requests unlink/removal */
} ObjectNodeHeader;

#define NODE_BODY(node) ((void *)((ObjectNodeHeader *)(node) + 1))
#define NODE_HEADER(body) ((ObjectNodeHeader *)(body) - 1)

extern ObjectNodeHeader scene_object_list_anchor;

/* Draw-callback registry (SLUS .bss, 32 slots): register_node files a node under its draw callback's slot and
 * registered_draw_objects[slot] heads that callback's chain (draw_prev / chain_next / draw_slot above);
 * dispatch_registered_draw_callbacks calls each callback with the chain's body, position and sprite. */
extern int (*registered_draw_callbacks[0x20])();
extern ObjectNodeHeader *registered_draw_objects[0x20];
/* Returns pool storage containing this header and a flag-selected body. */
ObjectNodeHeader *allocate_flagged_object_node(int flags);

#endif
