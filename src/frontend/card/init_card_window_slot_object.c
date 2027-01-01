#include "common.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "frontend/card/slot_marker.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/libcard.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_menu.h"
#include "shared/object_node_flags.h"

/* Create or reset a slot record, initialize its body, install its callback and return it. */
CardDevSlotWindow *init_card_window_slot_object(ObjectNodeHeader *owner, s32 slot_index) {
    CardDevSlotWindow *record;
    CardDevMenu10 *body;

    record = &card_dev_window_slot_objects[slot_index];
    body = &record->body;

    if (slot_index >= CARD_SLOT_COUNT) {
        card_server_printf(card_window_slot_assert_format, card_window_slot_assert_filename, 0x12B);
        card_server_exit(1);
    }
    if (slot_index < 0) {
        card_server_printf(card_window_slot_assert_format, card_window_slot_assert_filename, 0x12C);
        card_server_exit(1);
    }

    if (card_server_find_active_list_node(record) == 0) {
        record = card_server_initialize_scene_object_in_buffer(0, record, 0xD8);
        if (record == NULL) {
            card_server_printf(card_window_slot_assert_format, card_window_slot_assert_filename, 0x12F);
            card_server_exit(1);
        }
        card_server_register_node(record, card_dev_render_panel_hierarchy);
    } else {
        card_dev_destroy_slot_window(record);
        record->node.flags &= ~NODE_REMOVE;
        card_server_bzero(body, 0x340);
    }

    card_dev_init_slot_window_menu_entries(body, 10);
    record->node.sprite = (SpriteFrameState *)&body->frame;
    body->frame.next = card_dev_bind_slot_window_template(body->entries);
    card_dev_initialize_slot_window(body, owner, slot_index);
    record->node.update_callback = card_dev_stop_slot_window_updates;
    return record;
}
