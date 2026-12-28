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
void *init_card_info_object(ObjectNodeHeader *owner, s32 info_value) {
    CardDevInfoNode *base;
    CardDevSlotDetails *card_state;

    base = &card_dev_info_object;
    card_state = NODE_BODY(base);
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
        bzero_8007BFE0(card_state, 0xDFC);
    }
    card_state->selected_slot = info_value;
    initialize_menu_primitive_entries(card_state, 0x15);
    base->template_node = &card_state->template_node;
    card_state->template_node.next = link_card_info_panel_entries(card_state->entries);
    card_dev_initialize_slot_details(card_state, owner);
    base->update_callback = 0;
    return base;
}
