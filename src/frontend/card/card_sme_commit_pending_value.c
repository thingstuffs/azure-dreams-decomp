#include "frontend/libcard/card_chooser.h"
#include "shared/object_node.h"
#include "common.h"
#include "frontend/card.h"
#include "shared/object_node_flags.h"

/* Resume chooser input when its notice sets the completion flag. */
void card_sme_resume_input_when_task_done(CardChooserBody *menu) {
    ObjectNodeHeader *node = NODE_HEADER(menu);
    u16 flags;

    flags = node->flags;
    if (flags & NODE_TASK_DONE) {
        node->flags = flags & ~NODE_TASK_DONE;
        node->update_callback = menu->resume_input;
    }
}
