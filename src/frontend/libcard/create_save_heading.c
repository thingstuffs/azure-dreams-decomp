#include "frontend/libcard.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "main/data.h"
#include "sdk/libc.h"
#include "slus.h"



/* Creates the save heading for the owner, or clears and reuses the one still active. Returns its node. */
ObjectNodeHeader *create_save_heading(ObjectNodeHeader *owner)
{
    ObjectNodeHeader *object;
    CardHeadingDrawState *work_state;

    object = card_save_heading_object;
    work_state = NODE_BODY(card_save_heading_object);
    if (find_active_list_node(object) == 0) {
        object = initialize_scene_object_in_buffer(0, object, 0x68);
        register_node(object, card_boot_render_panel_hierarchy);
    } else {
        card_boot_destroy_command_panel(object);
        object->flags &= ~NODE_REMOVE;
        bzero(work_state, 0x180);
    }

    initialize_save_heading_draw_state(work_state, SAVE_HEADING_COUNT);
    object->sprite = &work_state->display;
    work_state->display.next = link_save_heading_draw_nodes(work_state->links);
    prepare_save_heading_layout(work_state, owner);
    return object;
}
