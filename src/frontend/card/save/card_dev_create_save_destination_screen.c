#include "shared/object_node.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/load.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"

/* Creates the screen that saves to a chosen card slot, with its background, information and slot display, and sets it
 * to build its slot windows next. Returns it or null. */
CardDevSaveDestinationNode *card_dev_create_save_destination_screen(ObjectNodeHeader *request, s32 mode) {
    CardDevSaveDestinationNode *object;

    object = card_server_allocate_flagged_object_node(0);
    if (object != NULL) {
        object->body.mode = mode;
        card_dev_forward_save_screen_request(&object->body, request);
        card_dev_erase_temp_slot_file();
        card_dev_cache_slot_summary();
        object->body.background = init_card_background_object(&object->node, NULL);
        object->body.information = init_card_info_object(&object->node, object->body.selection);
        object->body.slot_display = init_card_sme_object(object);
        object->body.window_count = 0;
        object->node.update_callback = card_dev_build_save_destination_windows;
    }
    return object;
}
