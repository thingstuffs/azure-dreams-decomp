#include "frontend/libcard_callbacks_api.h"
#include "common.h"
#include "frontend/libcard/save_menu.h"
#include "frontend/libcard.h"
#include "shared/object_node_flags.h"

/* Once the task this node started is done, continues with the saved callback. */
void card_boot_restore_saved_selection_callback(void *object_data) {
    u16 flags;
    ObjectNodeHeader *object_header;

    object_header = NODE_HEADER(object_data);
    flags = object_header->flags;
    if (flags & NODE_TASK_DONE) {
        CardSlotMenuState *state = object_data;

        object_header->flags = flags & ~NODE_TASK_DONE;
        NODE_HEADER(object_data)->update_callback = state->saved_callback;
    }
}
