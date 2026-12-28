#ifndef SHARED_OBJECT_FLAGS_H
#define SHARED_OBJECT_FLAGS_H

#include "common.h"

/* The object flag block is one object used from every image.  Its `flags` word gets the 0x8000 bit
 * (OBJECT_REMOVE_PENDING) when an object is marked finished; an object's own header word gets the same
 * mark when a countdown or a motion ends.  update_nodes_and_render_frame tests the bit before it removes the
 * marked nodes.
 * Some routines reach the first word as the scalar object_removal_flags instead.
 * The word at +0x08 is primary_actor_record, declared as its own object; the bytes are only reserved here. */
typedef struct ObjectFlagBlock {
    /* 0x00 */ unsigned int flags; /* global object flags; 0x8000 records that an object was marked complete */
    /* 0x04 */ unsigned char saved_display_flags;    /* used by the SLUS and MAIN images only */
    /* 0x05 */ unsigned char pad_05[3]; /* never accessed */
    /* 0x08 */ unsigned char unk_08[4]; /* a pointer word, declared as its own object */
    /* 0x0C */ unsigned char saved_draw_mode;    /* used by the SLUS and MAIN images only */
    /* 0x0D */ unsigned char pad_0D[3]; /* never accessed */
} ObjectFlagBlock;

extern ObjectFlagBlock object_flag_block;

/* object_flag_block.flags as a variable of its own. Its users come out with the marks in another order when they
 * store the member. */
extern s32 object_removal_flags;


/* Source/target identifiers passed to copy_flag_state_to_target. */
typedef struct FlagTestTargetPair16 {
    short source_flag;
    short target_flag;
} FlagTestTargetPair16;


#include "shared/object_node_flags.h"

/* update_nodes_and_render_frame tests this summary bit before removing marked nodes. */
#define OBJECT_REMOVE_PENDING 0x8000

/* Asks update_nodes_and_render_frame to remove the object whose body is `body`: marks its node and the shared flag word.
 * Use it as a statement of its own inside braces. Needs shared/object_node.h. */
#define NODE_MARK_REMOVE(body) { NODE_HEADER(body)->flags |= NODE_REMOVE; object_flag_block.flags |= OBJECT_REMOVE_PENDING; }

#endif
