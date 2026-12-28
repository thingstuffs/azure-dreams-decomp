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
ObjectNodeHeader *card_boot_create_or_reset_slot_details(ObjectNodeHeader *parent, s32 selected_slot, s32 mode)
{
    ObjectNodeHeader *base;
    CardBootSlotDetails *work;

    base = card_boot_slot_details_object;
    work = NODE_BODY(card_boot_slot_details_object);
    if (find_active_list_node(base) == 0) {
        base = initialize_scene_object_in_buffer(0, base, 0x394);
        register_node(base, card_boot_render_panel_hierarchy);
    } else {
        func_80024EEC(base);
        base->flags &= ~NODE_REMOVE;
        bzero(work, 0xE30);
    }

    work->selected_slot = selected_slot;
    work->mode = mode;
    card_boot_init_slot_details_nodes(work, 0x15);
    base->sprite = &work->heading;
    work->heading.next = card_boot_link_slot_details_entries(work->pointers);
    card_boot_init_slot_details(work, parent);
    base->update_callback = 0;
    return base;
}
