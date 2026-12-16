#include "shared/object_node.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/save_operation.h"
#include "frontend/card/server_imports.h"

#ifndef NULL
#define NULL 0
#endif

/* Creates and initializes state and installs its update callback. */
CardSaveScreenState *card_dev_create_save_screen(ObjectNodeHeader *request) {
    CardSaveOperationBody *body_2;
    CardSaveScreenState *state;

    state = func_8003C714(0, card_save_screen_initial_data, 0x1C);
    body_2 = &state->body;
    card_dev_run_init_hook(body_2, request);
    run_slot_operation_code_five();
    card_dev_cache_slot_summary();
    body_2->slot_mode = 1;
    body_2->background = init_card_background_object(&state->node, &body_2->slot_mode);
    body_2->options = init_card_options_object(&state->node);
    body_2->information = init_card_info_object(&state->node, body_2->entry_index);
    state->body.window_index = 0;
    state->node.update_callback = card_devkit_build_save_slot_windows;
    return state;
}
