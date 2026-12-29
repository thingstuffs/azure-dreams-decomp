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
    if (find_active_list_node_80047FD8(object) == 0) {
        object = initialize_scene_object_in_buffer_8003C714(0, object, 0x118);
        if (object == 0) {
            printf_8007C040(card_options_assert_format, card_options_assert_filename, 0x151);
            exit_8007BEF0(1);
        }
        func_80040560(object, card_dev_render_panel_hierarchy);
    } else {
        card_dev_destroy_command_panel(NODE_HEADER(panel));
        card_options_object_flags &= ~NODE_REMOVE;
        bzero_8007BFE0(panel, 0x440);
    }
    card_dev_init_options_menu_entries(panel, CARD_OPTION_ENTRIES);
    object->sprite = (struct SpriteFrameState *)&panel->template_node;
    panel->template_node.next = card_dev_bind_panel_template(panel->entries);
    card_dev_initialize_command_panel(panel, owner);
    object->update_callback = card_animate_selection_marker_rows;
    card_animate_selection_marker_rows(panel);
    return object;
}
