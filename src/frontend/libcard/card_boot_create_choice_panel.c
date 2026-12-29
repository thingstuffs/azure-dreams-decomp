#include "common.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard/paired_choice.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "main/data.h"
#include "sdk/libc.h"
#include "slus.h"
#include "frontend/libcard.h"

/* Create or reset the shared choice panel, initialize four display nodes, set the selection and install the update
 * for both cursors. */
ObjectNodeHeader *card_boot_create_choice_panel(ObjectNodeHeader *owner, s32 selection)
{
    ObjectNodeHeader *object;
    CardChoiceOwner *choice;

    object = &card_boot_choice_panel_node.header;
    choice = NODE_BODY(object);
    if (find_active_list_node(object) == 0) {
        object = initialize_scene_object_in_buffer(0, object, 0x45);
        register_node(object, card_boot_render_panel_hierarchy);
    } else {
        card_boot_mark_node_for_removal(object);
        object->flags &= ~NODE_REMOVE;
        bzero(choice, 0xF0);
    }
    init_card_choice_nodes(choice, 4);
    object->sprite = (struct SpriteFrameState *)&choice->display;
    choice->display.next = card_boot_link_choice_panel_nodes(choice->pointers);
    choice->selection = selection;
    card_boot_initialize_paired_choice_panel(choice, owner);
    object->update_callback = advance_card_boot_stream_pair;
    return object;
}
