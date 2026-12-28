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
ObjectNodeHeader *init_card_sme_object(struct CardDevLoadNode *owner) {
    ObjectNodeHeader *obj = &card_sme_object.node;
    CardDevMenu4 *card_state = NODE_BODY(obj);

    if (find_active_list_node_80047FD8(obj) == 0) {
        obj = initialize_scene_object_in_buffer_8003C714(0, obj, 0x68);
        if (obj == 0) {
            printf_8007C040(card_sme_assert_format, card_sme_assert_filename, 0xEE);
            exit_8007BEF0(1);
        }
        func_80040560(obj, card_dev_render_panel_hierarchy);
    } else {

        card_dev_destroy_command_panel(obj);
        card_sme_object.node.flags &= ~NODE_REMOVE;
        bzero_8007BFE0(card_state, 0x180);
    }
    card_dev_init_sme_menu_entries(card_state, 4);
    obj->sprite = (struct SpriteFrameState *)&card_state->frame;
    card_state->frame.next = card_dev_bind_info_template(card_state->entries);
    card_dev_prepare_save_heading_layout(card_state, owner);
    return obj;
}
