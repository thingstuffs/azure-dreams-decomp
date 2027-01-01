#include "shared/object_node.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/server_imports.h"

/* Creates the screen that loads, copies or deletes saves, with its background, options and information, and sets it
 * to build its slot windows next. */
CardSaveScreenState *card_dev_create_load_and_manage_screen(ObjectNodeHeader *request) {
    CardSaveOperationBody *body;
    CardSaveScreenState *save_screen;

    save_screen = card_server_initialize_scene_object_in_buffer(0, card_save_screen_storage, 0x1C);
    body = &save_screen->body;
    card_dev_forward_load_screen_request(body, request);
    card_dev_erase_temp_slot_file();
    card_dev_cache_slot_summary();
    body->slot_mode = CARD_FOCUS_SLOTS;
    body->background = init_card_background_object(&save_screen->node, &body->slot_mode);
    body->options = init_card_options_object(&save_screen->node);
    body->information = init_card_info_object(&save_screen->node, body->entry_index);
    save_screen->body.window_index = 0;
    save_screen->node.update_callback = card_devkit_build_save_slot_windows;
    return save_screen;
}
