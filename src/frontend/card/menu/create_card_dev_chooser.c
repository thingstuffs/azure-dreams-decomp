#include "common.h"
#include "frontend/card/slot_details.h"
#include "shared/object_node.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"
#include "frontend/card.h"
#include "frontend/libcard/card_chooser.h"

/* Create or reset the card slot screen for the request and mode; its parts are built by its next update. */
CardChooser *create_card_dev_chooser(ObjectNodeHeader *request, s32 mode) {
    CardChooser *effect = &card_slot_screen_effect_node;
    CardChooserBody *chooser = &effect->body;
    if (card_server_find_active_list_node(effect) ||
        ((effect = card_server_initialize_scene_object_in_buffer(0, effect, 0x19)) == NULL &&
         (card_server_printf(card_memory_assert_format, card_memory_assert_filename, 0x173), card_server_exit(1), 1))) {
        release_devkit_node_handles(&effect->header);
        card_slot_screen_effect_flags &= ~NODE_REMOVE;
        card_server_bzero(chooser, 0x44);
    }
    set_card_chooser_request_and_mode(chooser, request, mode);
    effect->header.update_callback = card_dev_create_slot_screen_objects;
    return effect;
}
