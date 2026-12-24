#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "frontend/card.h"
#include "frontend/settings.h"

/* Once the task it started is done, creates the settings controller and asks for its own removal. */
void create_settings_controller_and_flag_removal(void *entry_arg) {
    if (NODE_HEADER(entry_arg)->flags & NODE_TASK_DONE) {
        create_settings_controller();
        NODE_MARK_REMOVE(entry_arg);
    }
}
