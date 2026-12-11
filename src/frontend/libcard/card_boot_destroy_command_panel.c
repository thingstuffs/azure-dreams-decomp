#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Releases a three-row panel's text and flags its node and the object list for removal, when the panel exists. */
void card_boot_destroy_command_panel(ObjectNodeHeader *record) {
    CardCommandPanelBody *panel;

    if (record != 0) {
        panel = NODE_BODY(record);
        card_boot_release_command_panel_text(panel);
        NODE_HEADER(panel)->flags = NODE_HEADER(panel)->flags | NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}
