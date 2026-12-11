#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"

#include "engine/effect.h"
#include "engine/effect/cd_sequence.h"

extern s32 D_800814A0;

/* Clear the owner's sequence word, count the sequence complete in the owner, and set bit 0x8000 in the sequence
 * node's, each child's and the global flags. */
void mark_group_for_removal(ObjectNodeHeader *node)
{
    Controller **owner_slot;
    s32 child_index;
    ObjectNodeHeader *child;
    ObjectNodeHeader **child_cursor;
    CdCueSequenceBody *sequence = NODE_BODY(node);

    sequence->owner->group = 0;
    child_index = 0;
    sequence->owner->finished++;
    owner_slot = &sequence->owner;
    child_cursor = (ObjectNodeHeader **)owner_slot;
    do {
        child = child_cursor[4];
        D_800814A0 |= OBJECT_REMOVE_PENDING;
        child->flags |= 0x8000;
        child_cursor++;
        child_index++;
    } while (child_index < 16);

    /* The sequence node's flags, addressed back from the body slot: NODE_HEADER(owner_slot)->flags, the same
     * halfword, compiles to other bytes (unit compare, 11 Dec). */
    (*(u16 *)((u8 *)owner_slot - 2)) |= NODE_REMOVE;
    D_800814A0 |= OBJECT_REMOVE_PENDING;
}
