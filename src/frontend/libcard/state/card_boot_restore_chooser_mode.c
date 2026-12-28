#include "common.h"
#include "shared/object_node.h"
#include "frontend/libcard/state.h"
#include "shared/object_node_flags.h"

/* Restore the chooser callback when its notice completes. */
void card_boot_resume_input_when_task_done(CardChooserBody *menu) {
    u16 flags;
    ObjectNodeHeader *base_record;

    base_record = NODE_HEADER(menu);
    flags = base_record->flags;
    if (flags & NODE_TASK_DONE) {
        base_record->flags = flags & ~NODE_TASK_DONE;
        NODE_HEADER(menu)->update_callback = menu->resume_input;
    }
}
