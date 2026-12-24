#include "common.h"
#include "engine/effect/resource_transition.h"
#include "engine/text.h"
#include "shared/object_node_flags.h"

/* Once the task this node started is done, tells the owner the same and asks for its own removal. */
void propagate_linked_removal_request(struct ResourceTransitionBody *body)
{
    ObjectNodeHeader *self = NODE_HEADER(body);

    if (self->flags & NODE_TASK_DONE) {
        self->flags &= ~NODE_TASK_DONE;
        body->owner->flags |= NODE_TASK_DONE;
        set_object_and_global_removal_flag(self);
    }
}
