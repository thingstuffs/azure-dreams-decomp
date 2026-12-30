#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"

/* Marks the command panel's node for removal, if there is a panel; releasing its three labels does nothing. */
void card_boot_destroy_command_panel(ObjectNodeHeader *header) {
    CardCommandPanelBody *panel;

    if (header != NULL) {
        panel = NODE_BODY(header);
        card_boot_release_command_panel_text(panel);
        NODE_MARK_REMOVE(panel);
    }
}
