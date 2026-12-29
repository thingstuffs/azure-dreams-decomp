#include "frontend/card/slot_details.h"
#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "main/data.h"
#include "town/menu.h"
#include "frontend/card/server_imports.h"
#include "frontend/libcard.h"
#include "frontend/card/server_aliases.h"

/* Creates the card information panel, or resets it if active, for the given slot, with 21 entries; returns its node. */
void *init_card_info_object(ObjectNodeHeader *owner, s32 selected_slot) {
    CardDevInfoNode *base;
    CardDevSlotDetails *panel;

    base = &card_dev_info_object;
    panel = NODE_BODY(base);
    if (find_active_list_node_80047FD8(base) == 0) {
        base = initialize_scene_object_in_buffer_8003C714(0, base, 0x387);
        if (base == 0) {
            printf_8007C040(card_info_assert_format, card_info_assert_filename, 0x1A0);
            exit_8007BEF0(1);
        }
        func_80040560(base, card_dev_render_panel_hierarchy);
    } else {
        card_dev_refresh_info_object(base);
        card_dev_info_object.flags &= 0x7FFF;
        bzero_8007BFE0(panel, 0xDFC);
    }
    panel->selected_slot = selected_slot;
    initialize_menu_primitive_entries(panel, 0x15);
    base->template_node = &panel->template_node;
    panel->template_node.next = link_card_info_panel_entries(panel->entries);
    card_dev_initialize_slot_details(panel, owner);
    base->update_callback = 0;
    return base;
}
