#include "common.h"
#include "frontend/libcard.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "main/data.h"
#include "sdk/libc.h"
#include "slus.h"
#include "frontend/libcard/message.h"

/* Creates or resets the object, initializes its state, and runs its update callback. */
ObjectNodeHeader *card_boot_create_command_panel(ObjectNodeHeader *owner)
{
    ObjectNodeHeader *object;
    CardCommandPanelBody *panel;

    object = &card_command_panel_object.header;
    panel = NODE_BODY(object);
    if (find_active_list_node(object) == 0) {
        object = initialize_scene_object_in_buffer(0, object, 0x112);
        register_node(object, card_boot_render_panel_hierarchy);
    } else {
        card_boot_destroy_command_panel(object);
        object->flags &= ~NODE_REMOVE;
        bzero(panel, 0x428);
    }

    init_card_continue_nodes(panel, CARD_COMMAND_ENTRIES);
    object->sprite = (struct SpriteFrameState *)&panel->display;
    panel->display.next = card_boot_link_command_panel_nodes(panel->entries);
    card_boot_init_command_panel(panel, owner);
    object->update_callback = card_boot_animate_command_panel_selection;
    card_boot_animate_command_panel_selection(panel);
    return object;
}
