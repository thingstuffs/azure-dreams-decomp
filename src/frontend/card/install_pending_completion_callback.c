#include "frontend/card/save_operation.h"
#include "shared/object_node.h"
#include "common.h"
#include "frontend/card.h"
#include "shared/object_node_flags.h"



/* Copy the saved callback to this node's update slot when flag 0x2000 is set. */
void install_pending_completion_callback(CardSaveOperationBody *operation) {
    ObjectNodeHeader *node = NODE_HEADER(operation);
    u16 flags;

    flags = node->flags;
    if (flags & NODE_TASK_DONE) {
        node->flags = flags & ~NODE_TASK_DONE;
        node->update_callback = operation->completion_callback;
    }
}
