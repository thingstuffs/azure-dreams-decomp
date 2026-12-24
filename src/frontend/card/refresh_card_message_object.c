#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

#include "frontend/card/message_display.h"
#include "frontend/card/server_aliases.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"

/* Processes the global state, optionally flags its linked object, and returns the state value. */
s32 refresh_card_message_object(s32 flag_linked_object) {
    CardDevDialogDisplay *state_data = NODE_BODY(card_message_object);

    if (find_active_list_node_80047FD8(NODE_HEADER(state_data)) != 0) {
        if (flag_linked_object != 0) {
            state_data->owner->flags |= NODE_TASK_DONE;
        }
        fade_four_entries(state_data);
        NODE_HEADER(state_data)->flags |= NODE_REMOVE;
        card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
    }
    return state_data->selection;
}
