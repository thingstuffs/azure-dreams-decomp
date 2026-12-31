#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "frontend/card.h"
#include "frontend/card/choice_panel.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"
#include "frontend/card/slot_assert_bytes.h"
#include "frontend/libcard.h"
#include "main/data.h"

/* The slot menu of the development card screen. The name of this file is the developers' own: the asserts print it. */

/* Creates the card slot menu, or resets it if active, with its four entries and row graphics; returns its node. */
ObjectNodeHeader *init_card_slot_object(ObjectNodeHeader *owner) {
    ObjectNodeHeader *base;
    CardDevSlotMenu *slot_state;

    base = card_dev_slot_object;
    slot_state = NODE_BODY(card_dev_slot_object);
    if (card_server_find_active_list_node(base) == 0) {
        base = card_server_initialize_scene_object_in_buffer(0, base, 0x42);
        if (base == NULL) {
            card_server_printf(card_slot_assert_format, card_slot_filename, 0x136);
            card_server_exit(1);
        }
        card_server_register_node(base, card_dev_render_panel_hierarchy);
    } else {
        card_dev_mark_required_node_for_removal(base);
        card_slot_object_flags &= ~NODE_REMOVE;
        card_server_bzero(slot_state, 0xE4);
    }
    card_dev_init_slot_entry_tables(slot_state, 4);
    base->sprite = (struct SpriteFrameState *)&slot_state->frame;
    slot_state->frame.next = card_dev_bind_slot_rows_template(slot_state->entry_table);
    card_dev_init_slot_pair_panel(slot_state, owner);
    base->update_callback = card_dev_advance_slot_stream_pair;
    return base;
}

/* Marks the given node for removal and sets OBJECT_REMOVE_PENDING; asserts that the node is not null. */
void card_dev_mark_required_node_for_removal(ObjectNodeHeader *slot) {
    if (slot == NULL) {
        card_server_printf(card_slot_assert_format, card_slot_filename, 0x14B);
        card_server_exit(1);
    }
    slot->flags |= NODE_REMOVE;
    card_ui_dirty_flags |= OBJECT_REMOVE_PENDING;
}

/* Assert that the menu node is not null, store its new selection and update the paired slot rows. */
void card_dev_set_slot_value_checked(ObjectNodeHeader *node, s32 selection) {
    CardDevSlotMenu *panel;

    panel = NODE_BODY(node);
    if (node == NULL) {
        card_server_printf(card_slot_assert_format, card_slot_filename, 0x153);
        card_server_exit(1);
    }
    panel->selection = selection;
    card_dev_refresh_slot_pair_display(panel);
}
