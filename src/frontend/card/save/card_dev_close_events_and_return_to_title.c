#include "common.h"
#include "shared/runtime_dispatch.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Set the card effect mode to 2, close card events and request the title scene. */
void card_dev_close_events_and_return_to_title(void) {
    card_dev_effect_mode = 2;
    card_dev_close_events();
    card_server_request_scene_dispatch_state(SCENE_TITLE);
}
