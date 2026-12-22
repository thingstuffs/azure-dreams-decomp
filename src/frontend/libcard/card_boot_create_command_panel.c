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
    CardCommandPanelBody *state;

    object = card_command_panel_object;
    state = NODE_BODY(object);
    if (find_active_list_node(object) == 0) {
        object = initialize_scene_object_in_buffer(0, object, 0x112);
        register_node(object, (s32 (*)())card_boot_render_panel_hierarchy);
    } else {
        card_boot_destroy_command_panel(object);
        object->flags &= ~NODE_REMOVE;
        bzero(state, 0x428);
    }

    init_card_continue_nodes(state, CARD_COMMAND_ENTRIES);
    object->sprite = state->sprite;
    state->chain = card_boot_link_command_panel_nodes(state->entries);
    card_boot_init_command_panel(state, owner);
    object->update_callback = (void (*)())card_boot_animate_command_panel_selection;
    card_boot_animate_command_panel_selection(state);
    return object;
}
