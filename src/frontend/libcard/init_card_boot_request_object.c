#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/scene.h"
#include "frontend/libcard.h"
#include "main/data.h"
#include "sdk/libc.h"
#include "slus.h"
#include "shared/object_node_flags.h"

/* card_boot_chooser_node is declared with its full size on purpose; without it the access does not match. */




/* Create or reset the shared node and initialize its request and mode. */
CardChooser *init_card_boot_request_object(ObjectNodeHeader *request, s32 mode) {
    CardChooser *node = &card_boot_chooser_node;
    CardChooserBody *node_data = &node->body;

    if (find_active_list_node(node) == 0) {
        node = initialize_scene_object_in_buffer(0, node, 25);
    } else {
        card_boot_destroy_card_chooser(&node->header);
        node->header.flags &= ~NODE_REMOVE;
        bzero(node_data, 0x44);
    }
    runtime_dispatch_state.control_flags |= SCENE_RESET_LOCKED;
    card_boot_init_channel_record(node_data, request, mode);
    node->header.update_callback = card_boot_create_menu_child_panels;
    return node;
}
