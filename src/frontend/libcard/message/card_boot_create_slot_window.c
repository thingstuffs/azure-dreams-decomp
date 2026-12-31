#include "frontend/libcard/slot_list.h"
#include "common.h"
#include "frontend/libcard.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "main/data.h"
#include "sdk/libc.h"
#include "slus.h"
#include "frontend/libcard/message.h"

/* Create or reset the indexed slot window, link its ten entries to the frame, fill the display and return the node. */
struct ObjectNodeHeader *card_boot_create_slot_window(struct ObjectNodeHeader *parent_object, s32 object_index) {
    ObjectNodeHeader *object;
    CardSlotWindow *window;

    object = &card_boot_slot_window_nodes[object_index].header;
    window = NODE_BODY(object);
    if (find_active_list_node(object) == NULL) {
        object = init_scene_object_in_buffer(0, object, 0xF9);
        register_node(object, card_boot_render_panel_hierarchy);
    } else {
        card_boot_destroy_slot_window(object);
        object->flags &= ~NODE_REMOVE;
        bzero(window, 0x3C4);
    }
    init_card_slot_list_nodes(window, 0xA);
    object->sprite = (struct SpriteFrameState *)&window->frame;
    window->frame.next = card_boot_link_slot_window_entries(window->pointers);
    card_boot_initialize_slot_window(window, parent_object, object_index);
    object->update_callback = card_boot_stop_slot_window_updates;
    return object;
}
