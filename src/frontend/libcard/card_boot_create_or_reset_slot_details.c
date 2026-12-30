#include "frontend/libcard/command_panel.h"
#include "frontend/libcard/slot_list.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "main/data.h"
#include "sdk/libc.h"
#include "slus.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard.h"

/* Create the slot details panel, or reset it if active, for the slot and mode, with 21 display nodes; return its
 * node. */
ObjectNodeHeader *card_boot_create_or_reset_slot_details(ObjectNodeHeader *parent, s32 selected_slot, s32 mode) {
    ObjectNodeHeader *base;
    CardBootSlotDetails *panel;

    base = &card_boot_slot_details_object.header;
    panel = NODE_BODY(base);
    if (find_active_list_node(base) == NULL) {
        base = init_scene_object_in_buffer(0, base, 0x394);
        register_node(base, card_boot_render_panel_hierarchy);
    } else {
        card_boot_destroy_slot_details(base);
        base->flags &= ~NODE_REMOVE;
        bzero(panel, 0xE30);
    }

    panel->selected_slot = selected_slot;
    panel->mode = mode;
    card_boot_init_slot_details_nodes(panel, 0x15);
    base->sprite = (struct SpriteFrameState *)&panel->heading;
    panel->heading.next = card_boot_link_slot_details_entries(panel->pointers);
    card_boot_init_slot_details(panel, parent);
    base->update_callback = NULL;
    return base;
}
