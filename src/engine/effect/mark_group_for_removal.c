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
    s32 child_index;
    ObjectNodeHeader *child;
    CdCueSequenceBody *sequence = NODE_BODY(node);

    sequence->owner->group = 0;
    child_index = 0;
    sequence->owner->finished++;
    do {
        child = sequence->children[child_index];
        D_800814A0 |= OBJECT_REMOVE_PENDING;
        child->flags |= NODE_REMOVE;
        child_index++;
    } while (child_index < 16);

    {
        u16 *flags = &NODE_HEADER(sequence)->flags;
        *flags |= NODE_REMOVE;
    }
    D_800814A0 |= OBJECT_REMOVE_PENDING;
}
