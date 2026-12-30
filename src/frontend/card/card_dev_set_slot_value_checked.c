#include "shared/object_node.h"
#include "frontend/card/choice_panel.h"
#include "common.h"
#include "frontend/card/slot_assert_bytes.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"





/* Assert that the menu node is not null, store its new selection and update the paired slot rows. */
void card_dev_set_slot_value_checked(ObjectNodeHeader *node, s32 selection) {
    CardDevSlotMenu *panel;

    panel = NODE_BODY(node);
    if (node == 0) {
        card_server_printf(card_slot_assert_format, card_slot_filename, 0x153);
        card_server_exit(1);
    }
    panel->selection = selection;
    card_dev_refresh_slot_pair_display(panel);
}
