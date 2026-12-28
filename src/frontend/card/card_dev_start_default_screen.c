#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_imports.h"

/* Set the global mode to 2 and invoke the transition routines. */
void card_dev_close_events_and_return_to_title(void) {
    card_dev_effect_mode = 2;
    card_dev_close_events();
    request_scene_dispatch_state_8003D548(3);
}
