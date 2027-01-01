#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/slot_details.h"
#include "frontend/libcard/card_chooser.h"
#include "main/data.h"

/* Opens and closes the card chooser of the development card screen. The name of this file is the developers' own: the
 * asserts print it. */

/* Create or reset the card slot screen for the request and mode; its parts are built by its next update. */
CardChooser *card_dev_create_or_reset_chooser(ObjectNodeHeader *request, s32 mode) {
    CardChooser *effect = &card_slot_screen_effect_node;
    CardChooserBody *chooser = &effect->body;
    if (card_server_find_active_list_node(effect) == 0) {
        if ((effect = card_server_initialize_scene_object_in_buffer(0, effect, 0x19)) == NULL) {
            card_server_printf(card_memory_assert_format, card_memory_assert_filename, 0x173);
            card_server_exit(1);
        }
    } else {
        release_devkit_node_handles(&effect->header);
        card_slot_screen_effect_flags &= ~NODE_REMOVE;
        card_server_bzero(chooser, 0x44);
    }
    set_card_chooser_request_and_mode(chooser, request, mode);
    effect->header.update_callback = card_dev_create_slot_screen_objects;
    return effect;
}

/* Close the card chooser: mark its backdrop, its choices menu and its own node for removal; assert that the node is
 * not null. */
void release_devkit_node_handles(ObjectNodeHeader *node) {
    CardChooserBody *menu;

    if (node == NULL) {
        card_server_printf(card_memory_assert_format, card_memory_assert_filename, 0x183);
        card_server_exit(1);
    }
    menu = NODE_BODY(node);
    card_dev_mark_node_for_removal(menu->backdrop);
    card_dev_mark_required_node_for_removal(menu->choices);
    node->flags |= NODE_REMOVE;
    card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
}
