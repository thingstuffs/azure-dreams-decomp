#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "frontend/card.h"
#include "frontend/settings.h"

/* Once the task it started is done, creates the title menu and asks for its own removal. */
void create_title_menu_when_task_done(void *entry_arg) {
    if (NODE_HEADER(entry_arg)->flags & NODE_TASK_DONE) {
        create_title_menu();
        NODE_MARK_REMOVE(entry_arg);
    }
}
