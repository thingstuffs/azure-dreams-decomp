/* Start the card server and open or close the memory card chooser. */
struct ObjectNodeHeader;
#include "frontend/libcard/card_chooser_open_and_close.h"
#include "dungeon/system.h"
#include "shared/object_flags.h"
#include "frontend/libcard.h"
#include "frontend/card.h"

/* Close the timer 2 update event, set animation_tick_scale to 1 and start the card server. */
void card_boot_stop_timer_and_init_server(void) {
    close_timer_2_update_event();
    animation_tick_scale = ANIMATION_ONE_FIELD;
    card_boot_init_server();
}

/* Release the chooser's backdrop and choices and mark its node for removal; in mode 2 also set up the shared fade. */
void card_boot_destroy_card_chooser(ObjectNodeHeader *node) {
    CardChooserBody *chooser = NODE_BODY(node);

    set_object_cleanup_flag(chooser->backdrop);
    card_boot_mark_node_for_removal(chooser->choices);
    if (chooser->mode == CARD_REQUEST_DUNGEON_SAVE) {
        configure_shared_fade_primitive();
    }
    node->flags |= NODE_REMOVE;
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}

/* Run setup and dispatch the request in mode 1. */
CardChooser *card_boot_open_save_slot_selection(ObjectNodeHeader *request) {
    card_boot_stop_timer_and_init_server();
    return card_boot_create_or_reset_chooser(request, CARD_REQUEST_SAVE);
}

/* Save and clear the blind flag, then open the card request in mode 2. */
CardChooser *card_boot_open_request_mode_two(ObjectNodeHeader *request) {
    save_and_clear_actor_blind_flag();
    card_boot_stop_timer_and_init_server();
    return card_boot_create_or_reset_chooser(request, CARD_REQUEST_DUNGEON_SAVE);
}

/* Set the projection distance to 512 and the screen centre to (160, 120), then open the chooser in mode 0. */
CardChooser *card_boot_open_request_at_screen_center(ObjectNodeHeader *request) {
    card_boot_stop_timer_and_init_server();
    g_game_work.view.projection_distance = 512;
    SetGeomScreen(512);
    SetGeomOffset(160, 120);
    return card_boot_create_or_reset_chooser(request, CARD_REQUEST_MANAGE);
}
