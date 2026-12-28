#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"

#include "engine/effect.h"
#include "engine/effect/cd_sequence.h"


/* Clear the owner's sequence word, count the sequence complete in the owner, and ask for the removal of the
 * sequence node and its 16 children. */
void mark_group_for_removal(ObjectNodeHeader *node)
{
    s32 child_index;
    ObjectNodeHeader *child;
    CdCueSequenceBody *sequence = NODE_BODY(node);

    sequence->owner->cue_sequence_node = 0;
    child_index = 0;
    sequence->owner->finished++;
    do {
        child = sequence->children[child_index];
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        child->flags |= NODE_REMOVE;
        child_index++;
    } while (child_index < 16);

    {
        u16 *flags = &NODE_HEADER(sequence)->flags;
        *flags |= NODE_REMOVE;
    }
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
