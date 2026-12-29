#include "frontend/libcard_callbacks_api.h"
#include "common.h"
#include "frontend/libcard/save_menu.h"
#include "frontend/libcard.h"
#include "shared/object_node_flags.h"

/* Once the task this node started is done, continues with the saved callback. */
void card_boot_restore_saved_selection_callback(void *body) {
    u16 flags;
    ObjectNodeHeader *object_header;

    object_header = NODE_HEADER(body);
    flags = object_header->flags;
    if (flags & NODE_TASK_DONE) {
        CardSlotMenuState *menu = body;

        object_header->flags = flags & ~NODE_TASK_DONE;
        NODE_HEADER(body)->update_callback = menu->saved_callback;
    }
}
