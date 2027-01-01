#include "frontend/card/server_menu.h"
#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/libcard.h"
#include "frontend/card/server_aliases.h"
#include "shared/object_node_flags.h"

/* Creates the card save heading object, or resets it if active, with four entries and the heading layout; returns its
 * node. */
ObjectNodeHeader *init_card_sme_object(struct CardDevSaveDestinationNode *owner) {
    ObjectNodeHeader *obj = &card_sme_object.node;
    CardDevMenu4 *heading = NODE_BODY(obj);

    if (card_server_find_active_list_node(obj) == 0) {
        obj = card_server_initialize_scene_object_in_buffer(0, obj, 0x68);
        if (obj == NULL) {
            card_server_printf(card_sme_assert_format, card_sme_assert_filename, 0xEE);
            card_server_exit(1);
        }
        card_server_register_node(obj, card_dev_render_panel_hierarchy);
    } else {

        card_dev_destroy_command_panel(obj);
        card_sme_object.node.flags &= ~NODE_REMOVE;
        card_server_bzero(heading, 0x180);
    }
    card_dev_init_sme_menu_entries(heading, SAVE_HEADING_COUNT);
    obj->sprite = (struct SpriteFrameState *)&heading->prefix.frame;
    heading->prefix.frame.next = card_dev_bind_info_template(heading->prefix.entries);
    card_dev_prepare_save_heading_layout(heading, owner);
    return obj;
}
