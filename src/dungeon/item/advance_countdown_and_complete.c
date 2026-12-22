#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/item.h"


/* Advance the counter and set completion flags when the countdown expires. */
void advance_countdown_and_complete(CompletionCountdownBody *body)
{
    body->ticks_elapsed++;
    if (--body->ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
