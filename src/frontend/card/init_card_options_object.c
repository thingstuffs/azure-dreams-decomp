#include "common.h"
#include "frontend/card/command_panel.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/libcard.h"
#include "frontend/card/server_aliases.h"

/* Initializes the memory card options panel, clearing and rebuilding it if already active. Starts the selection
 * marker animation and returns the panel. */
ObjectNodeHeader *init_card_options_object(ObjectNodeHeader *owner) {
    ObjectNodeHeader *object = card_dev_options_object;
    CardDevCommandPanel *panel;

    panel = NODE_BODY(object);
    if (card_server_find_active_list_node(object) == 0) {
        object = card_server_initialize_scene_object_in_buffer(0, object, 0x118);
        if (object == NULL) {
            card_server_printf(card_options_assert_format, card_options_assert_filename, 0x151);
            card_server_exit(1);
        }
        card_server_register_node(object, card_dev_render_panel_hierarchy);
    } else {
        card_dev_destroy_command_panel(NODE_HEADER(panel));
        card_options_object_flags &= ~NODE_REMOVE;
        card_server_bzero(panel, 0x440);
    }
    card_dev_init_options_menu_entries(panel, CARD_OPTION_ENTRIES);
    object->sprite = (struct SpriteFrameState *)&panel->template_node;
    panel->template_node.next = card_dev_bind_panel_template(panel->entries);
    card_dev_initialize_command_panel(panel, owner);
    object->update_callback = card_animate_selection_marker_rows;
    card_animate_selection_marker_rows(panel);
    return object;
}
