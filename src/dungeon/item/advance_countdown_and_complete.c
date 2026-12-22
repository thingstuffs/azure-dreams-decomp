#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Node body of the completion countdown: a tick counter and the ticks left before the node is removed. */
typedef struct CompletionCountdownBody {
    u8 pad_0[8];
    s32 ticks_elapsed;
    u8 pad_C[4];
    s16 ticks_left;
} CompletionCountdownBody;

/* Advance the counter and set completion flags when the countdown expires. */
void advance_countdown_and_complete(CompletionCountdownBody *state)
{
    state->ticks_elapsed++;
    if (--state->ticks_left <= 0) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
