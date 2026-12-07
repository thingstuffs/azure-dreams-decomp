
struct ObjectNodeHeader;
/* Card boot stop timer and init server.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:main/func_80014C60.
 */
#include "frontend/libcard/card_boot_stop_timer_and_init_server_g01041.h"
#include "shared/object_flags.h"
#include "frontend/libcard.h"
#include "frontend/card.h"

/* Run setup callbacks and set the active flag. */
void card_boot_stop_timer_and_init_server(void) {
    close_timer_2_update_event();
    animation_tick_scale = 1;
    card_boot_init_server();
}

/* Process the entry's values and set its local and global status flags. */
void card_boot_destroy_card_chooser(Struct80014C90 *entry) {
    CardChooserBody *entry_data = (CardChooserBody *)(&entry->header + 1);

    set_object_cleanup_flag((u16 *)entry_data->backdrop);
    card_boot_mark_object_complete(entry_data->choices);
    if (entry->mode == 2) {
        configure_shared_fade_primitive();
    }
    entry->header.flags |= 0x8000;
    D_800814A0 |= OBJECT_REMOVE_PENDING;
}

/* Run setup and dispatch the request in mode 1. */
CardChooser *card_boot_open_save_slot_selection(ObjectNodeHeader *request) {
    card_boot_stop_timer_and_init_server();
    return init_card_boot_request_object(request, 1);
}

/* Run the extra setup callback and dispatch the request in mode 2. */
CardChooser *card_boot_open_request_mode_two(ObjectNodeHeader *request) {
    save_and_clear_actor_blind_flag();
    card_boot_stop_timer_and_init_server();
    return init_card_boot_request_object(request, 2);
}

/* Set up the request with scale 512 and center (160, 120), then dispatch in mode 0. */
CardChooser *card_boot_open_request_at_screen_center(ObjectNodeHeader *request) {
    card_boot_stop_timer_and_init_server();
    g_game_work.view.projection_distance = 0x200;
    SetGeomScreen(0x200);
    SetGeomOffset(0xA0, 0x78);
    return init_card_boot_request_object(request, 0);
}
