#include "common.h"
#include "frontend/card/slot_details.h"
#include "frontend/libcard/card_chooser.h"
#include "shared/object_node.h"
#include "frontend/card.h"
#include "town/devkit.h"
#include "frontend/card/server_imports.h"

#include "town/data.h"

/* Creates the card chooser node, or resets it if active, stores the request and mode, and sets
 * card_dev_create_slot_screen_objects to run next. */
void *init_card_dev_slot_screen_object(ObjectNodeHeader *request, s32 mode) {
    CardChooser *object;
    struct CardChooserBody *chooser;

    object = &card_slot_screen_effect_node;
    chooser = &object->body;
    if (card_server_find_active_list_node(object) == 0) {
        object = card_server_initialize_scene_object_in_buffer(0, &card_slot_screen_effect_node, 0x19);
        if (object == NULL) {
            card_server_printf(card_memory_assert_format, card_memory_assert_filename, 0x173);
            card_server_exit(1);
        }
    } else {
        release_devkit_node_handles(&object->header);
        card_slot_screen_effect_flags_store_alias[0] = card_slot_screen_effect_flags_load_alias[0] & 0x7FFF;
        card_server_bzero(chooser, 0x44);
    }
    set_card_chooser_request_and_mode(chooser, request, mode);
    object->header.update_callback = card_dev_create_slot_screen_objects;
    return object;
}
